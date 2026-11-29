// FtpSession.cpp
#include "FtpSession.h"
#include "StaticFileHandler.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHostAddress>
#include <QStringList>

namespace {

// Normalizes a virtual (jailed) path: resolves "." and ".." segments in the
// virtual namespace only, never allowing escape above the virtual root "/".
QString normalizeVirtualPath(const QString &path)
{
    QStringList in = path.split('/', Qt::SkipEmptyParts);
    QStringList out;
    for (const QString &seg : in) {
        if (seg == ".")
            continue;
        if (seg == "..") {
            if (!out.isEmpty())
                out.removeLast();
            continue;
        }
        out.append(seg);
    }
    return "/" + out.join('/');
}

} // namespace

FtpSession::FtpSession(QSslSocket *controlSocket, QString ftpRootDir, Authenticator authenticator,
                       bool ftpsAvailable, QSslConfiguration sslConfiguration, FtpServerOptions options,
                       QObject *parent)
    : QObject(parent), m_socket(controlSocket), m_ftpRootDir(std::move(ftpRootDir)),
      m_authenticator(std::move(authenticator)), m_ftpsAvailable(ftpsAvailable),
      m_sslConfig(std::move(sslConfiguration)), m_options(std::move(options))
{
    m_socket->setParent(this);
    m_clientAddress = m_socket->peerAddress().toString();

    connect(m_socket, &QTcpSocket::readyRead, this, &FtpSession::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &FtpSession::onDisconnected);
    connect(m_socket, &QSslSocket::encrypted, this, [this]() {
        m_controlEncrypted = true;
        emit tlsEnabled(m_clientAddress);
    });
    connect(m_socket, &QSslSocket::errorOccurred, this,
            [this](QAbstractSocket::SocketError) {
                if (!m_controlEncrypted)
                    emit tlsFailed(m_clientAddress, m_socket->errorString());
            });

    reply(220, m_options.welcomeBanner);
}

void FtpSession::reply(int code, const QString &message)
{
    if (m_socket->state() == QAbstractSocket::ConnectedState) {
        m_socket->write(QString("%1 %2\r\n").arg(code).arg(message).toUtf8());
        m_socket->flush();
    }
}

void FtpSession::replyMultiline(int code, const QStringList &lines)
{
    if (m_socket->state() != QAbstractSocket::ConnectedState)
        return;

    QByteArray out;
    for (int i = 0; i < lines.size(); ++i) {
        if (i < lines.size() - 1)
            out += QString("%1-%2\r\n").arg(code).arg(lines[i]).toUtf8();
        else
            out += QString("%1 %2\r\n").arg(code).arg(lines[i]).toUtf8();
    }
    m_socket->write(out);
    m_socket->flush();
}

void FtpSession::onReadyRead()
{
    m_lineBuffer += m_socket->readAll();

    int idx;
    while ((idx = m_lineBuffer.indexOf('\n')) >= 0) {
        QByteArray rawLine = m_lineBuffer.left(idx);
        m_lineBuffer.remove(0, idx + 1);
        if (rawLine.endsWith('\r'))
            rawLine.chop(1);

        QString line = QString::fromUtf8(rawLine).trimmed();
        if (line.isEmpty())
            continue;

        int sp = line.indexOf(' ');
        QString verb = (sp >= 0 ? line.left(sp) : line).toUpper();
        QString arg = (sp >= 0 ? line.mid(sp + 1) : QString());

        // Don't log PASS arguments in plaintext.
        emit commandLogged(m_clientAddress, verb == "PASS" ? "PASS ****" : line);

        dispatch(verb, arg);
    }
}

void FtpSession::onDisconnected()
{
    emit closed(m_clientAddress);
    deleteLater();
}

void FtpSession::dispatch(const QString &verb, const QString &arg)
{
    if (verb == "USER") { cmdUser(arg); return; }
    if (verb == "PASS") { cmdPass(arg); return; }
    if (verb == "QUIT") { cmdQuit(); return; }
    if (verb == "SYST") { cmdSyst(); return; }
    if (verb == "FEAT") { cmdFeat(); return; }
    if (verb == "TYPE") { cmdType(arg); return; }
    if (verb == "NOOP") { cmdNoop(); return; }
    if (verb == "PWD" || verb == "XPWD") { cmdPwd(); return; }
    if (verb == "CWD" || verb == "XCWD") { cmdCwd(arg); return; }
    if (verb == "CDUP" || verb == "XCUP") { cmdCdup(); return; }
    if (verb == "MKD" || verb == "XMKD") { cmdMkd(arg); return; }
    if (verb == "RMD" || verb == "XRMD") { cmdRmd(arg); return; }
    if (verb == "DELE") { cmdDele(arg); return; }
    if (verb == "SIZE") { cmdSize(arg); return; }
    if (verb == "PASV") { cmdPasv(); return; }
    if (verb == "PORT") { cmdPort(arg); return; }
    if (verb == "LIST") { cmdList(arg, false); return; }
    if (verb == "NLST") { cmdList(arg, true); return; }
    if (verb == "RETR") { cmdRetr(arg); return; }
    if (verb == "STOR") { cmdStor(arg); return; }
    if (verb == "AUTH") { cmdAuth(arg); return; }
    if (verb == "PBSZ") { cmdPbsz(arg); return; }
    if (verb == "PROT") { cmdProt(arg); return; }

    reply(502, "Command not implemented.");
}

// --- Authentication -----------------------------------------------------

void FtpSession::cmdUser(const QString &arg)
{
    m_pendingUsername = arg;
    m_loggedIn = false;
    reply(331, "User name okay, need password.");
}

void FtpSession::cmdPass(const QString &arg)
{
    if (m_pendingUsername.isEmpty()) {
        reply(503, "Login with USER first.");
        return;
    }

    if (m_authenticator && m_authenticator(m_pendingUsername, arg)) {
        m_username = m_pendingUsername;
        m_loggedIn = true;
        m_virtualCwd = "/";

        QDir().mkpath(homeDirectory()); // create the user's isolated home directory on first login

        emit loginSucceeded(m_clientAddress, m_username);
        reply(230, "Login successful.");
    } else {
        emit loginFailed(m_clientAddress, m_pendingUsername);
        reply(530, "Login incorrect.");
    }

    m_pendingUsername.clear();
}

bool FtpSession::requireLoggedIn()
{
    if (!m_loggedIn) {
        reply(530, "Please login with USER and PASS.");
        return false;
    }
    return true;
}

QString FtpSession::homeDirectory() const
{
    // Each account is isolated to <ftpRoot>/<username> - directory isolation
    // per the SSS, derived automatically from the username so no extra
    // per-user configuration is required.
    return QDir(m_ftpRootDir).filePath(m_username);
}

// --- Informational --------------------------------------------------------

void FtpSession::cmdQuit()
{
    reply(221, "Goodbye.");
    m_socket->disconnectFromHost();
}

void FtpSession::cmdSyst()
{
    reply(215, "UNIX Type: L8");
}

void FtpSession::cmdFeat()
{
    QStringList lines = { "Features:", " PASV", " SIZE", " UTF8" };
    if (m_ftpsAvailable)
        lines << " AUTH TLS" << " PBSZ" << " PROT";
    lines << "End";
    replyMultiline(211, lines);
}

void FtpSession::cmdType(const QString &arg)
{
    QString t = arg.trimmed().toUpper();
    if (t == "A" || t == "I")
        reply(200, "Type set to " + t + ".");
    else
        reply(504, "Type not supported.");
}

void FtpSession::cmdNoop()
{
    reply(200, "NOOP ok.");
}

// --- FTPS (explicit AUTH TLS) -----------------------------------------------------

void FtpSession::cmdAuth(const QString &arg)
{
    QString mechanism = arg.trimmed().toUpper();

    if (!m_ftpsAvailable) {
        reply(502, "Command not implemented.");
        return;
    }
    if (mechanism != "TLS" && mechanism != "SSL") {
        reply(504, "Only AUTH TLS is supported.");
        return;
    }
    if (m_controlEncrypted) {
        reply(503, "Already using TLS.");
        return;
    }

    // The 234 reply MUST be sent in plain text before the TLS handshake begins -
    // the client reads it, then immediately starts its side of the handshake.
    reply(234, "AUTH TLS successful, initiating TLS handshake.");

    m_socket->setSslConfiguration(m_sslConfig);
    m_socket->startServerEncryption();
}

void FtpSession::cmdPbsz(const QString &arg)
{
    // Protection Buffer Size is meaningless for TLS (only relevant to legacy
    // SSH-style FTP security mechanisms); RFC 4217 says to just accept 0.
    Q_UNUSED(arg);
    reply(200, "PBSZ=0");
}

void FtpSession::cmdProt(const QString &arg)
{
    QString level = arg.trimmed().toUpper();

    if (level == "P") {
        m_dataProtectionPrivate = true;
        reply(200, "Protection level set to Private (data channel will be encrypted).");
    } else if (level == "C") {
        m_dataProtectionPrivate = false;
        reply(200, "Protection level set to Clear.");
    } else {
        reply(504, "Protection level not supported.");
    }
}

// --- Path helpers -----------------------------------------------------

QString FtpSession::resolveVirtualPath(const QString &arg) const
{
    if (arg.isEmpty())
        return m_virtualCwd;

    QString combined = arg.startsWith('/') ? arg : (m_virtualCwd.endsWith('/')
                                                          ? m_virtualCwd + arg
                                                          : m_virtualCwd + "/" + arg);
    return normalizeVirtualPath(combined);
}

QString FtpSession::realPathFor(const QString &virtualPath, bool *ok) const
{
    QString real = StaticFileHandler::resolveSafePath(homeDirectory(), virtualPath);
    if (ok)
        *ok = !real.isEmpty();
    return real;
}

// --- Directory navigation -----------------------------------------------------

void FtpSession::cmdPwd()
{
    if (!requireLoggedIn()) return;
    reply(257, "\"" + m_virtualCwd + "\" is the current directory.");
}

void FtpSession::cmdCwd(const QString &arg)
{
    if (!requireLoggedIn()) return;

    QString newVirtual = resolveVirtualPath(arg);
    bool ok = false;
    QString real = realPathFor(newVirtual, &ok);

    if (!ok || !QFileInfo(real).isDir()) {
        reply(550, "Failed to change directory.");
        return;
    }

    m_virtualCwd = newVirtual;
    reply(250, "Directory successfully changed.");
}

void FtpSession::cmdCdup()
{
    cmdCwd("..");
}

void FtpSession::cmdMkd(const QString &arg)
{
    if (!requireLoggedIn()) return;

    QString newVirtual = resolveVirtualPath(arg);
    bool ok = false;
    QString real = realPathFor(newVirtual, &ok);

    if (!ok || !QDir().mkpath(real)) {
        reply(550, "Failed to create directory.");
        return;
    }

    reply(257, "\"" + newVirtual + "\" directory created.");
}

void FtpSession::cmdRmd(const QString &arg)
{
    if (!requireLoggedIn()) return;

    QString target = resolveVirtualPath(arg);
    bool ok = false;
    QString real = realPathFor(target, &ok);

    if (target == "/") {
        reply(550, "Cannot remove home directory.");
        return;
    }

    if (!ok || !QDir(real).exists() || !QDir().rmdir(real)) {
        reply(550, "Failed to remove directory.");
        return;
    }

    reply(250, "Directory removed.");
}

void FtpSession::cmdDele(const QString &arg)
{
    if (!requireLoggedIn()) return;

    QString target = resolveVirtualPath(arg);
    bool ok = false;
    QString real = realPathFor(target, &ok);

    if (!ok || !QFileInfo(real).isFile() || !QFile::remove(real)) {
        reply(550, "Failed to delete file.");
        return;
    }

    reply(250, "File deleted.");
}

void FtpSession::cmdSize(const QString &arg)
{
    if (!requireLoggedIn()) return;

    QString target = resolveVirtualPath(arg);
    bool ok = false;
    QString real = realPathFor(target, &ok);
    QFileInfo info(real);

    if (!ok || !info.isFile()) {
        reply(550, "Could not get file size.");
        return;
    }

    reply(213, QString::number(info.size()));
}

// --- Data channel setup -----------------------------------------------------

void FtpSession::cmdPasv()
{
    if (!requireLoggedIn()) return;

    m_dataChannel = new FtpDataChannel(this);
    m_dataChannel->setEncryption(m_dataProtectionPrivate, m_sslConfig);
    quint16 port = m_dataChannel->startPassive(m_socket->localAddress(),
                                                m_options.passivePortMin, m_options.passivePortMax);

    if (port == 0) {
        reply(425, "Cannot open passive connection.");
        return;
    }

    QHostAddress addr = m_socket->localAddress();
    QString ipStr = addr.protocol() == QAbstractSocket::IPv6Protocol
                        ? QHostAddress(QHostAddress::LocalHost).toString() // fall back for IPv6 local tests
                        : addr.toString();

    QStringList octets = ipStr.split('.');
    if (octets.size() != 4) octets = { "127", "0", "0", "1" };

    reply(227, QString("Entering Passive Mode (%1,%2,%3,%4,%5,%6).")
                   .arg(octets[0], octets[1], octets[2], octets[3])
                   .arg(port >> 8).arg(port & 0xFF));
}

void FtpSession::cmdPort(const QString &arg)
{
    if (!requireLoggedIn()) return;

    QStringList parts = arg.split(',');
    if (parts.size() != 6) {
        reply(501, "Syntax error in PORT command.");
        return;
    }

    QHostAddress addr(QString("%1.%2.%3.%4").arg(parts[0], parts[1], parts[2], parts[3]));
    quint16 port = static_cast<quint16>((parts[4].toUInt() << 8) + parts[5].toUInt());

    m_dataChannel = new FtpDataChannel(this);
    m_dataChannel->setEncryption(m_dataProtectionPrivate, m_sslConfig);
    m_dataChannel->prepareActive(addr, port);
    reply(200, "PORT command successful.");
}

// --- Transfers -----------------------------------------------------

void FtpSession::cmdList(const QString &arg, bool nameListOnly)
{
    if (!requireLoggedIn()) return;

    if (!m_dataChannel || !m_dataChannel->isConfigured()) {
        reply(425, "Use PASV or PORT first.");
        return;
    }

    QString target = resolveVirtualPath(arg);
    bool ok = false;
    QString real = realPathFor(target, &ok);

    if (!ok || !QDir(real).exists()) {
        reply(450, "Directory not found.");
        return;
    }

    QFileInfoList entries = QDir(real).entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot, QDir::Name);

    QByteArray listing;
    for (const QFileInfo &fi : entries) {
        if (nameListOnly) {
            listing += fi.fileName().toUtf8() + "\r\n";
        } else {
            QString perms = fi.isDir() ? "drwxr-xr-x" : "-rw-r--r--";
            QString date = fi.lastModified().toString("MMM dd hh:mm");
            listing += QString("%1 1 ftp ftp %2 %3 %4\r\n")
                           .arg(perms)
                           .arg(fi.size(), 10)
                           .arg(date)
                           .arg(fi.fileName())
                           .toUtf8();
        }
    }

    reply(150, "Here comes the directory listing.");

    m_dataChannel->requestSocket([this, listing](QTcpSocket *dataSocket) {
        if (!dataSocket) {
            reply(425, "Could not establish data connection.");
            return;
        }
        dataSocket->write(listing);
        dataSocket->flush();
        dataSocket->disconnectFromHost();
        reply(226, "Directory send OK.");
    });
}

void FtpSession::cmdRetr(const QString &arg)
{
    if (!requireLoggedIn()) return;

    if (!m_dataChannel || !m_dataChannel->isConfigured()) {
        reply(425, "Use PASV or PORT first.");
        return;
    }

    QString target = resolveVirtualPath(arg);
    bool ok = false;
    QString real = realPathFor(target, &ok);

    if (!ok || !QFileInfo(real).isFile()) {
        reply(550, "File not found.");
        return;
    }

    reply(150, "Opening data connection for file transfer.");

    QString username = m_username;
    QString clientAddress = m_clientAddress;
    QString fileNameForLog = target;

    m_dataChannel->requestSocket([this, real, username, clientAddress, fileNameForLog](QTcpSocket *dataSocket) {
        if (!dataSocket) {
            reply(425, "Could not establish data connection.");
            return;
        }

        auto *file = new QFile(real, dataSocket);
        if (!file->open(QIODevice::ReadOnly)) {
            reply(550, "Could not open file for reading.");
            dataSocket->disconnectFromHost();
            return;
        }

        // Stream the file in 64 KB chunks, waiting for the socket's write
        // buffer to drain before queueing the next chunk. This keeps memory
        // use flat regardless of file size, per the "efficient I/O for
        // large transfers" requirement.
        struct TransferState {
            qint64 bytesSent = 0;
            bool finished = false;
            QMetaObject::Connection bytesWrittenConn;
        };
        auto state = std::make_shared<TransferState>();
        auto sendNextChunk = std::make_shared<std::function<void()>>();

        *sendNextChunk = [this, file, dataSocket, state, sendNextChunk, username, clientAddress, fileNameForLog]() {
            if (state->finished)
                return; // guard against a straggling bytesWritten firing after completion

            if (file->atEnd()) {
                state->finished = true;
                QObject::disconnect(state->bytesWrittenConn);
                emit fileTransferred(clientAddress, username, "download", fileNameForLog, state->bytesSent);
                reply(226, "Transfer complete.");
                dataSocket->disconnectFromHost();
                file->deleteLater();
                return;
            }

            QByteArray chunk = file->read(64 * 1024);
            state->bytesSent += chunk.size();
            dataSocket->write(chunk);
        };

        state->bytesWrittenConn = connect(dataSocket, &QTcpSocket::bytesWritten, this,
                                           [sendNextChunk]() { (*sendNextChunk)(); });
        (*sendNextChunk)();
    });
}

void FtpSession::cmdStor(const QString &arg)
{
    if (!requireLoggedIn()) return;

    if (!m_dataChannel || !m_dataChannel->isConfigured()) {
        reply(425, "Use PASV or PORT first.");
        return;
    }

    QString target = resolveVirtualPath(arg);
    bool ok = false;
    QString real = realPathFor(target, &ok);

    if (!ok || target == "/") {
        reply(553, "Invalid file name.");
        return;
    }

    reply(150, "Opening data connection for file transfer.");

    QString username = m_username;
    QString clientAddress = m_clientAddress;
    QString fileNameForLog = target;

    m_dataChannel->requestSocket([this, real, username, clientAddress, fileNameForLog](QTcpSocket *dataSocket) {
        if (!dataSocket) {
            reply(425, "Could not establish data connection.");
            return;
        }

        auto *file = new QFile(real, dataSocket);
        if (!file->open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            reply(550, "Could not open file for writing.");
            dataSocket->disconnectFromHost();
            return;
        }

        auto bytesReceived = std::make_shared<qint64>(0);
        auto finalized = std::make_shared<bool>(false);

        auto finalize = [this, file, bytesReceived, username, clientAddress, fileNameForLog, finalized]() {
            if (*finalized) return;
            *finalized = true;
            file->flush();
            file->close();
            emit fileTransferred(clientAddress, username, "upload", fileNameForLog, *bytesReceived);
            reply(226, "Transfer complete.");
            file->deleteLater();
        };

        connect(dataSocket, &QTcpSocket::readyRead, this, [file, dataSocket, bytesReceived]() {
            QByteArray chunk = dataSocket->readAll();
            *bytesReceived += chunk.size();
            file->write(chunk);
        });

        // readChannelFinished fires as soon as the peer signals it has no more
        // data to send (for TLS, this is the incoming close_notify) - finalize
        // right away AND actively close our side so our own close_notify goes
        // back immediately, instead of waiting passively for the full
        // connection teardown (disconnected()) which can leave a TLS client's
        // graceful unwrap() hanging on a reply that never comes.
        connect(dataSocket, &QTcpSocket::readChannelFinished, this, [dataSocket, finalize]() {
            finalize();
            dataSocket->disconnectFromHost();
        });

        connect(dataSocket, &QTcpSocket::disconnected, this, finalize);
    });
}
