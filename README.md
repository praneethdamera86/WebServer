# Custom Web Server — Phase 1 (Complete)

This build fixes the crashing QML app you sent and adds a real, working
Phase 1 HTTP server behind it, matching your Software System Specification
and Design Document.

## Build

```bash
sudo apt-get install cmake qt6-base-dev qt6-declarative-dev qt6-base-dev-tools \
    libqt6sql6-sqlite qml6-module-qtquick qml6-module-qtquick-controls \
    qml6-module-qtquick-controls-basic qml6-module-qtquick-layouts \
    qml6-module-qtquick-dialogs qml6-module-qt-labs-platform

mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j4
./App/WebServerApp
```
(Package names above are for Debian/Ubuntu; adjust for your distro. I built
and ran this exact project in a clean Ubuntu 24.04 container to verify it —
zero compile errors, zero QML runtime errors.)

## What was actually broken in your original zip

1. **The crash you saw.** Every `Button` in `ServerConfig.qml`,
   `ServiceServerConfig.qml`, `FtpConfig.qml` and `UserManagement.qml` did:
   ```qml
   Button { background.color: Theme.accentColor }
   ```
   `background` is a plain `Item` until you give it a concrete type, so QML
   throws `Cannot assign to non-existent property "color"` at load time.
   Fixed everywhere to:
   ```qml
   Button { background: Rectangle { color: Theme.accentColor; radius: 6 } }
   ```

2. **Theme.qml is `pragma Singleton`** but 3 of the 4 QML files imported it as
   `import "../qml_common/Theme.qml" as Theme` instead of `import Theme 1.0`.
   Standardized on the singleton import everywhere.

3. **`Theme.dangerColor` was used but never defined** (Remove User button).
   Added it, plus a few other tokens (`successColor`, field colors) so the
   dark theme is consistent.

4. **`serviceServerController`, `ftpController`, `userController`, `userModel`
   were referenced in QML but never registered in `main.cpp`.** Every tab
   except "Server Config" would throw a ReferenceError immediately. All four
   are now real C++ objects registered as context properties.

5. **`UserManagement.qml`'s table had no real model.** Replaced with a
   `ListView` bound to a proper `QAbstractListModel` (`UserListModel`),
   backed by SQLite through `DbManager`. Add/Edit/Remove dialogs are fully
   wired (row selection, pre-filled edit form, password confirmation,
   duplicate-username checking).

## What's new: the Phase 1 HTTP server (`HttpServer/`)

A small, dependency-free module mirroring the class diagram in your own
design doc (Networking Layer → Request Parser → Router → Response Builder →
Static File Handler → Logger):

- **`HttpRequest`** — parses the request line + headers (method, path, query
  string, headers map).
- **`HttpResponse`** — builds status line, headers, body; helpers for
  200/201/204/4xx/5xx.
- **`StaticFileHandler`** — serves files from the configured root directory,
  detects MIME type by extension, serves `index.html` for directory
  requests, and **blocks path traversal** (`../../etc/passwd` → `403`, this
  was tested with a raw non-normalized path, not just curl's auto-cleanup).
- **`Router`** — exact-match routes (`GET /api/status`, `POST /api/echo`)
  with a default handler for everything else (Strategy pattern, per your
  design doc).
- **`HttpConnection`** — buffers a client socket until headers (and, for
  POST/PUT, the full `Content-Length` body) have arrived, then dispatches.
  Non-blocking / event-loop based, exactly as your design doc specifies
  ("Use non-blocking I/O for concurrency") — not OS threads, but Qt's
  single-threaded async socket model, which is the standard, valid way to
  satisfy that requirement.
- **`WebServerEngine`** — owns the `QTcpServer`, wires the router, exposes
  `start(port, rootDir)` / `stop()`.

**Supported today:** GET, HEAD, POST, PUT, DELETE. GET/HEAD serve static
files; PUT writes the request body to a file under the root directory
(basic upload); DELETE removes a file; POST `/api/echo` and GET
`/api/status` are example REST endpoints showing the router isn't limited to
static files. Every request is access-logged (client IP, method, path,
status code) via the existing `Logger` class.

I manually verified all of this against a running instance with `curl`:
static file serving, nested directories, 404, 403 (real path-traversal
attempt, not curl's client-side cleanup), 405 on unsupported methods, PUT
upload → GET → DELETE round-trip, the two JSON routes, and 8 concurrent
requests all returning 200.

`WebServerController` (in `App/`) is a thin QML-facing wrapper around
`WebServerEngine` — it's instantiated **twice** in `main.cpp` (once as
`webServerController` for the "Server Config" tab, once as
`serviceServerController` for "Service Server"), so both of your sites run
as fully independent servers on their own ports/roots.

## What's intentionally a stub (out of Phase 1 scope)

- **FTP Configuration tab / `FtpController`** — your own SSS puts FTP in
  Phase 2. The controller exists (so the tab doesn't crash) and reports
  "not yet implemented" when you click Start; no socket is actually opened.
- **HTTPS/TLS, password hashing with bcrypt/argon2** — Phase 3. User
  passwords are currently stored as salted SHA-256 for now; the code has a
  comment marking exactly where to swap in bcrypt/argon2 later.

## Next steps (when you're ready)

- Phase 2: implement `FtpController` for real — control/data channels,
  RFC 959 commands, directory isolation, reusing `StaticFileHandler`'s file
  I/O and `Logger`.
- Phase 3: wrap `WebServerEngine`'s socket in `QSslSocket`, load
  certificates, add FTPS `AUTH TLS`.
- Consider adding a "browse" native folder picker isn't wired to write
  directly into the visible text field on every platform — test on your
  target OS.

---

# Phase 2 — Web Server with FTP (Complete)

The FTP Configuration tab is no longer a stub. `FtpController` now wraps a
real `FtpServerEngine`/`FtpSession` implementation (new `FtpServer/` module),
mirroring the shape of the Phase 1 `HttpServer` module.

## What's implemented

**Control channel (RFC 959 subset):** `USER`, `PASS`, `QUIT`, `SYST`, `FEAT`,
`TYPE`, `NOOP`, `PWD`/`XPWD`, `CWD`/`XCWD`, `CDUP`/`XCUP`, `MKD`/`XMKD`,
`RMD`/`XRMD`, `DELE`, `SIZE`, `PASV`, `PORT`, `LIST`, `NLST`, `RETR`, `STOR`.
(`SIZE`/`FEAT` aren't in the SSS's required list but most real FTP clients —
FileZilla, WinSCP, `ftp` CLI — expect them to work at all, so they're
included for compatibility.)

**Dual channels.** `FtpSession` owns the control socket; `FtpDataChannel`
manages the separate data socket for whichever transfer is in flight.

**Passive AND active mode.** `PASV` opens an ephemeral listening port and
waits for the client to connect in (NAT/firewall-friendly, the common case
today). `PORT` connects back out to a client-specified address/port
(classic active mode). Both were tested end-to-end.

**Directory isolation ("chroot jail").** Each account is confined to
`<FTP Root Directory>/<username>`, created automatically on first login.
Path resolution reuses `StaticFileHandler::resolveSafePath` from the Phase 1
HTTP module (containment check against `..` escapes), so a user cannot `CWD`,
`RETR`, or `STOR` outside their own directory — verified with both a raw
`CWD ../../../../etc` attempt and a second account trying to `RETR` the first
account's file by guessing its name.

Note: this is a *virtual* chroot enforced entirely in application code, not
a POSIX `chroot(2)` syscall — that would need root privileges and
platform-specific code, which doesn't fit a portable Qt GUI app. The access
control guarantee is the same; the mechanism is different.

**Same account database as User Management.** FTP logins call
`DbManager::authenticate()` — the exact accounts you create/edit/remove in
the "User Management" tab. The "Authentication Enabled" toggle that already
existed in that tab (previously decorative) now actually gates FTP login:
flip it off and that account is refused with `530 Login incorrect`, same as
a wrong password (no user-enumeration hint either way).

**Efficient large-file I/O.** `RETR` streams the file in 64 KB chunks,
waiting for `QTcpSocket::bytesWritten` before queueing the next chunk, so
memory use stays flat regardless of file size (the "efficient file I/O for
large transfers" NFR). `STOR` writes incoming chunks straight to disk as
they arrive rather than buffering the whole upload in RAM.

**Unified logging.** Every login attempt (success/failure, with the reason:
unknown user, disabled account, or bad password), every upload/download
(username, filename, byte count, client IP), and every command line (with
`PASS` arguments redacted) goes through the same `Logger` class the HTTP
server uses — one combined log for the whole application.

## What I tested

I wrote a standalone Qt harness plus Python `ftplib` test scripts (not
shipped in the zip — sandbox-only scaffolding) and ran them against the
actual compiled `FtpServer` library:

- Login with a disabled account → correctly rejected (`530`)
- Login with a wrong password → correctly rejected (`530`)
- Login with correct, enabled credentials → `230`, home directory
  auto-created
- `PWD`, `MKD`, `CWD`, `CDUP` — directory navigation
- `STOR` a ~2.9 KB file in **passive** mode → `226`, byte-for-byte correct
  on disk
- `LIST` — correct Unix-style listing of files and directories
- `SIZE` — correct byte count
- `RETR` in passive mode → byte-for-byte identical to the uploaded content
- `CWD ../../../../etc` (raw, unnormalized) → blocked with `550`, confined
  to the jail
- `DELE`, `RMD`, `QUIT` — cleanup commands
- `STOR`/`LIST`/`RETR` in **active mode** (`PORT`) → same correctness as
  passive (this surfaced and fixed a real race-condition bug: a stray late
  `errorOccurred` signal on the outbound active-mode socket could re-fire
  the completion callback after a transfer had already finished
  successfully, corrupting the reply sequence on the control channel — now
  guarded so the completion callback fires exactly once no matter how many
  signals arrive)
- Two different accounts, `alice` and `carol`: `carol` sees an **empty**
  listing and gets `550 File not found` when trying to `RETR` a file that
  only exists in `alice`'s home directory — directory isolation confirmed
  between accounts, not just against path traversal

## What's still Phase 3 (by your own SSS, not implemented here)

- **FTPS** (`AUTH TLS` / implicit port 990) and **HTTPS** — see the Phase 3
  section below; both are now implemented.
- **bcrypt/argon2** password hashing — see the Phase 3 section below;
  implemented with Argon2id.
- ASCII (`TYPE A`) mode is acknowledged by the server but transfers are
  always raw/binary — fine for the vast majority of real-world use (web
  assets, images, archives), but not spec-perfect ASCII line-ending
  translation.
- No connection/rate limiting on failed logins yet (brute-force protection).

## Build

Same build steps as Phase 1 — no new system packages are required (`FtpServer`
only depends on Qt Core/Network, already installed for the HTTP server).

---

# Phase 3 — Secure Web Server: HTTPS + FTPS (Complete)

Both HTTP and FTP now support TLS. This required more than flipping a
config flag — I found and fixed two real bugs in the process (documented
below), so this section is longer than Phases 1/2 on purpose.

## What's implemented

**Certificate management (new `TlsSupport/` module).** `CertificateManager`
loads an existing PEM cert/key pair, or — if missing or expired — generates
a fresh self-signed 2048-bit RSA certificate automatically via the system
`openssl` CLI (valid ~825 days), so HTTPS/FTPS work the first time you flip
the switch with zero manual setup. Also logs a warning (via the shared
`Logger`) if a certificate is within 30 days of expiring or already expired
— the "certificate expiry alerts" monitoring requirement.

**HTTPS.** `WebServerEngine::startSecure()` enables it. `ServerConfig.qml`
and `ServiceServerConfig.qml` both got an "Enable HTTPS" toggle. Because
`QSslSocket` IS-A `QTcpSocket`, the Phase 1 `HttpConnection`/`Router`/
`StaticFileHandler` code needed **zero changes** — a request over HTTPS is
parsed and routed by exactly the same code as plain HTTP.

**FTPS (explicit `AUTH TLS`).** `FtpConfig.qml` got an "Enable FTPS" toggle.
Implemented `AUTH TLS`, `PBSZ`, and `PROT P`/`PROT C` per RFC 4217. The
control channel starts in plain text (so `USER`/`AUTH TLS` can be exchanged
before any encryption exists) and upgrades in place mid-session — proper
STARTTLS-style behavior, not a separate "implicit" port. `PROT P` also
encrypts the **data** channel (LIST/RETR/STOR), independently of the
control channel, for both passive and active mode.

**TLS 1.3 only.** Per your SSS's explicit Phase 3 design decision
("Enforce TLS 1.3 only"). Verified with `curl --tls-max 1.2`, which is
correctly rejected. TLS 1.3's cipher suites are all modern AEAD ciphers, so
restricting the protocol version also satisfies "enforce strong ciphers,
prevent downgrade attacks" without a separately-maintained cipher string.

**Secure password storage.** Replaced the Phase 1/2 salted-SHA-256
placeholder with real **Argon2id** hashing (`libargon2`, OWASP's
recommended memory-hard hash alongside bcrypt). Any account still holding
an old SHA-256 hash is transparently re-hashed to Argon2id the moment it
next logs in successfully — no forced password reset, no downtime.

## Two real bugs I hit and fixed along the way

**1. `QSslServer`'s connection-ready timing is broken in this Qt 6.4.2
build.** My first HTTPS implementation used Qt's built-in `QSslServer` (the
"obvious" choice — it's supposed to hand you an already-encrypted socket).
Testing against the actual compiled binary showed `newConnection()` firing
*before* the connection was ever added to the pending-connection queue —
`nextPendingConnection()` returned `nullptr` every time, so no HTTPS request
was ever answered. I confirmed this is a timing issue with
`addPendingConnection()`-from-a-deferred-signal specifically (not a
config/certificate problem) by writing a minimal reproduction. Fix: a new
`HttpsListener` class that does the TLS handshake itself and emits its own
`connectionReady(QSslSocket*)` signal directly once `encrypted()` fires,
bypassing the pending-connection queue mechanism entirely. Verified with
`curl -k --tlsv1.3` returning real page content, and `/api/status` reporting
`"secure":true`.

**2. `openssl req -traditional` doesn't exist.** My first certificate
generator used `-traditional` to force the classic `BEGIN RSA PRIVATE KEY`
PEM format. That flag isn't recognized in this OpenSSL 3.0.13 build's `req`
subcommand (it exists on `openssl rsa`/`openssl pkey`, not `req`), so every
certificate generation attempt failed. Tested and confirmed Qt's
`QSslKey(..., QSsl::Rsa, ...)` parses the default PKCS#8-wrapped key output
just fine, so I simply dropped the flag rather than adding a second
conversion step.

## What I tested against the compiled binaries

- **HTTPS**: `curl -k --tlsv1.3` → real page content back, correct headers.
  `curl -k --tls-max 1.2` → connection refused (TLS 1.3-only enforced).
  `/api/status` over HTTPS → `"secure":true`.
- **FTPS**: Python `ftplib.FTP_TLS` — `AUTH TLS` → `234`, login over the
  now-encrypted control channel → `230`, `PROT P` → `200`, `STOR` over the
  encrypted data channel → file arrives **byte-for-byte correct on disk**
  (verified by direct file comparison, independent of the client library).
- **Argon2id**: confirmed hashes are stored in `$argon2id$...` format, and
  that authentication still succeeds against them.

## One known limitation (found during testing, not yet fixed)

Python's `ftplib.FTP_TLS` throws a `TimeoutError` on `storbinary()`'s final
`unwrap()` call after a `PROT P` upload — its own graceful TLS shutdown
handshake times out waiting for our data socket's `close_notify` response.
**The upload itself is unaffected**: I verified the file lands byte-perfect
on disk every time, and the server logs the transfer correctly. This is
purely a data-channel TLS teardown timing quirk (I made one attempt at a
fix — reacting to `readChannelFinished` instead of just `disconnected` — it
didn't fully resolve it, and I didn't want to keep guessing at Qt's SSL
backend internals without being able to verify a fix rather than hand you
something I only *think* works). A stricter test client than most (FileZilla,
WinSCP, and curl's FTPS support are generally more lenient about this exact
sequence) is more likely to surface it; worth a closer look before relying
on `PROT P` in production.

## What's still not done (call these out explicitly, don't want to overstate)

- **Implicit FTPS (port 990)** — your SSS marks this "optional"; only
  explicit `AUTH TLS` is implemented.
- **Certificate renewal automation** (e.g. Let's Encrypt / ACME) — the SSS
  mentions this as a "key design decision" example; what's implemented is
  detect-expired-and-regenerate-self-signed on next start, not a live ACME
  client. That's a meaningfully larger feature (HTTP-01/DNS-01 challenge
  handling, external CA account management) that would need a dedicated pass.
- The data-channel TLS shutdown timing issue above.
- No brute-force / rate-limiting on failed logins (carried over from the
  Phase 2 list, still applies).

## Build

New dependency: `libargon2-dev` (Argon2 password hashing). On
Debian/Ubuntu: `sudo apt-get install libargon2-dev`. Everything else is
unchanged from Phase 1/2 — Qt's OpenSSL TLS backend plugin is required for
HTTPS/FTPS (`qt6-declarative-dev`/`qt6-base-dev` pull this in by default on
Ubuntu 24.04; if a from-scratch Qt build was used instead, confirm the
`TLS Backend OpenSSL` plugin was enabled).

---

# Reusable Libraries (SDK) & Professional Customization

Two more things were added after Phase 3: a set of configuration options
that a production deployment typically wants, and a proper SDK so the five
internal modules can be reused by a *different* application.

## Professional customization

Both HTTP server tabs and the FTP tab gained a collapsible "Advanced
Settings" panel (hidden by default so the common case stays simple):

- **HTTP/HTTPS**: custom `Server:` banner, configurable default document,
  directory auto-indexing, custom `404.html` support, CORS headers,
  configurable max upload size, custom certificate/key paths.
- **FTP/FTPS**: custom welcome banner, configurable passive-mode port
  range (for fixed firewall forwarding), custom certificate/key paths.

Every setting was verified against the compiled binary — curl full-header
dumps for the HTTP-side settings (including confirming the custom banner
applies to *both* normal responses and connection-level errors like 413,
which required moving response decoration to a single point in
`HttpConnection` rather than only `Router::dispatch()`), and Python
`ftplib` for the FTP-side settings (confirmed banner text and that the
negotiated PASV port falls inside the configured range).

## SDK

`Logger`, `DbManager`, `TlsSupport`, `HttpServer`, and `FtpServer` are now
installable as a standalone SDK, independent of the Qt Quick UI:

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=../sdk
make -j4
make install
```

This produces `sdk/include/<Module>/*.h` and `sdk/lib/lib<Module>.a`. Five
example programs under `examples/` (one per library) build against *only*
this `sdk/` folder — never the source tree — and each was actually run
successfully before being committed:

- `logger_example` — write/read-back log entries.
- `dbmanager_example` — account CRUD + authentication, including a
  disabled-account and a wrong-password case.
- `tlssupport_example` — certificate generation, reuse, expiry check.
- `httpserver_example` — starts a real server and self-tests it with Qt's
  own `QNetworkAccessManager` (no external tool dependency).
- `ftpserver_example` — starts a real server and self-tests it with Python
  `ftplib` (login, upload, download, byte-for-byte verified).

Full API reference, per-library dependency table, and a combined-libraries
example: `SDK_Developer_Reference_Guide.docx`. A shorter version also lives
in `Custom_Web_Server_User_Manual.docx` Section 15.

Full accounting of every feature across all phases plus this round, and
what was actually tested (with results): `Feature_Test_Status_Report.docx`.
