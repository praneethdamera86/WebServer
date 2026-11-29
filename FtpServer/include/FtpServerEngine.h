// FtpServerEngine.h
// The FTP server engine: TCP listener for the control channel, spawning one
// FtpSession per client. Mirrors WebServerEngine's shape so the GUI-facing
// FtpController wrapper looks the same as WebServerController.
//
// Phase 3: setFtpsEnabled() turns on explicit FTPS (AUTH TLS) support for
// all sessions this engine spawns. The control listener always produces
// QSslSocket connections (via SslCapableTcpServer) so any session *could*
// upgrade to TLS - whether it actually offers to is gated by whether FTPS
// was enabled and a valid certificate was supplied.
#pragma once

#include <QObject>
#include <QSslConfiguration>
#include <QString>
#include <QTcpServer>
#include <functional>
#include "FtpServerOptions.h"

class FtpServerEngine : public QObject
{
    Q_OBJECT
public:
    using Authenticator = std::function<bool(const QString &, const QString &)>;

    explicit FtpServerEngine(QObject *parent = nullptr);

    /// authenticator validates USER/PASS credentials (typically backed by DbManager::authenticate).
    void setAuthenticator(Authenticator authenticator);

    /// Enables explicit FTPS (AUTH TLS / PBSZ / PROT) for sessions spawned after this call.
    void setFtpsEnabled(bool enabled, const QSslConfiguration &sslConfiguration = QSslConfiguration());

    /// Custom welcome banner + passive port range; call before start().
    void setOptions(const FtpServerOptions &options) { m_options = options; }

    bool start(quint16 port, const QString &rootDir, QString *errorMessage = nullptr);
    void stop();
    bool isRunning() const;
    quint16 port() const;
    bool isFtpsEnabled() const { return m_ftpsEnabled; }

signals:
    void clientConnected(const QString &clientAddress);
    void clientDisconnected(const QString &clientAddress);
    void loginSucceeded(const QString &clientAddress, const QString &username);
    void loginFailed(const QString &clientAddress, const QString &attemptedUsername);
    void fileTransferred(const QString &clientAddress, const QString &username,
                          const QString &direction, const QString &fileName, qint64 bytes);
    void tlsEnabled(const QString &clientAddress);
    void tlsFailed(const QString &clientAddress, const QString &reason);

private slots:
    void onNewConnection();

private:
    QTcpServer *m_server = nullptr; // an SslCapableTcpServer under the hood
    QString m_rootDir;
    Authenticator m_authenticator;
    bool m_ftpsEnabled = false;
    QSslConfiguration m_sslConfig;
    FtpServerOptions m_options;
};
