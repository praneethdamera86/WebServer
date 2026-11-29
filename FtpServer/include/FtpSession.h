// FtpSession.h
// One instance per connected FTP control channel. Parses RFC 959 commands
// line by line, authenticates against an injected authenticator callback,
// enforces per-user directory isolation ("virtual chroot jail" - path
// confinement enforced in software, since a real POSIX chroot(2) would
// require root privileges and isn't portable from a Qt GUI app), and drives
// the FtpDataChannel for LIST/RETR/STOR.
//
// Phase 3: supports explicit FTPS via AUTH TLS. The control socket is
// always a QSslSocket (see SslCapableTcpServer) but starts life
// unencrypted; AUTH TLS upgrades it in place mid-session. PBSZ/PROT
// negotiate whether the *data* channel is also encrypted.
#pragma once

#include "FtpDataChannel.h"
#include "FtpServerOptions.h"
#include <QObject>
#include <QSslConfiguration>
#include <QSslSocket>
#include <functional>

class FtpSession : public QObject
{
    Q_OBJECT
public:
    /// authenticator(username, password) -> true if credentials are valid and the account is enabled.
    using Authenticator = std::function<bool(const QString &, const QString &)>;

    FtpSession(QSslSocket *controlSocket, QString ftpRootDir, Authenticator authenticator,
               bool ftpsAvailable, QSslConfiguration sslConfiguration, FtpServerOptions options,
               QObject *parent = nullptr);

signals:
    void closed(const QString &clientAddress);
    void loginSucceeded(const QString &clientAddress, const QString &username);
    void loginFailed(const QString &clientAddress, const QString &attemptedUsername);
    void fileTransferred(const QString &clientAddress, const QString &username,
                          const QString &direction, const QString &fileName, qint64 bytes);
    void commandLogged(const QString &clientAddress, const QString &line);
    void tlsEnabled(const QString &clientAddress);
    void tlsFailed(const QString &clientAddress, const QString &reason);

private slots:
    void onReadyRead();
    void onDisconnected();

private:
    // --- command handlers ---
    void dispatch(const QString &verb, const QString &arg);
    void cmdUser(const QString &arg);
    void cmdPass(const QString &arg);
    void cmdQuit();
    void cmdSyst();
    void cmdFeat();
    void cmdType(const QString &arg);
    void cmdPwd();
    void cmdCwd(const QString &arg);
    void cmdCdup();
    void cmdMkd(const QString &arg);
    void cmdRmd(const QString &arg);
    void cmdDele(const QString &arg);
    void cmdSize(const QString &arg);
    void cmdPasv();
    void cmdPort(const QString &arg);
    void cmdList(const QString &arg, bool nameListOnly);
    void cmdRetr(const QString &arg);
    void cmdStor(const QString &arg);
    void cmdNoop();
    void cmdAuth(const QString &arg);
    void cmdPbsz(const QString &arg);
    void cmdProt(const QString &arg);

    // --- helpers ---
    void reply(int code, const QString &message);
    void replyMultiline(int code, const QStringList &lines);
    bool requireLoggedIn();
    QString resolveVirtualPath(const QString &arg) const; // combine cwd + arg into a normalized virtual path
    QString realPathFor(const QString &virtualPath, bool *ok) const; // virtual path -> real, jailed path
    QString homeDirectory() const;

    QSslSocket *m_socket;
    QString m_ftpRootDir;
    Authenticator m_authenticator;
    QByteArray m_lineBuffer;

    QString m_clientAddress;
    QString m_pendingUsername; // set by USER, consumed by PASS
    QString m_username;        // set once authenticated
    bool m_loggedIn = false;
    QString m_virtualCwd = "/";

    FtpDataChannel *m_dataChannel = nullptr;

    bool m_ftpsAvailable;         // whether this engine instance was started with FTPS enabled
    QSslConfiguration m_sslConfig;
    bool m_controlEncrypted = false;
    bool m_dataProtectionPrivate = false; // set via PROT P (vs PROT C, the default)
    FtpServerOptions m_options;
};
