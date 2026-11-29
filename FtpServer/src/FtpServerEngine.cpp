// FtpServerEngine.cpp
#include "FtpServerEngine.h"
#include "FtpSession.h"
#include "SslCapableTcpServer.h"
#include "Logger.h"

#include <QDir>
#include <QHostAddress>
#include <QSslSocket>

FtpServerEngine::FtpServerEngine(QObject *parent)
    : QObject(parent)
{
}

void FtpServerEngine::setAuthenticator(Authenticator authenticator)
{
    m_authenticator = std::move(authenticator);
}

void FtpServerEngine::setFtpsEnabled(bool enabled, const QSslConfiguration &sslConfiguration)
{
    m_ftpsEnabled = enabled;
    m_sslConfig = sslConfiguration;
}

bool FtpServerEngine::start(quint16 port, const QString &rootDir, QString *errorMessage)
{
    if (m_server && m_server->isListening())
        stop();
    delete m_server;

    m_rootDir = rootDir;
    QDir().mkpath(m_rootDir);

    // Always use the SSL-capable listener so a session can be upgraded via
    // AUTH TLS on demand; when FTPS is disabled, connections simply never
    // get offered TLS (cmdAuth() replies 502) and behave exactly like plain FTP.
    m_server = new SslCapableTcpServer();
    m_server->setParent(this);
    connect(m_server, &QTcpServer::newConnection, this, &FtpServerEngine::onNewConnection);

    if (!m_server->listen(QHostAddress::Any, port)) {
        QString err = m_server->errorString();
        if (errorMessage) *errorMessage = err;
        Logger::instance().write("ERROR", "FTP: failed to bind port " + QString::number(port) + " (" + err + ")");
        return false;
    }

    Logger::instance().write("INFO", QString("FTP: listening on port %1, root %2%3")
                              .arg(port).arg(rootDir, m_ftpsEnabled ? " (FTPS available via AUTH TLS)" : ""));
    return true;
}

void FtpServerEngine::stop()
{
    if (m_server && m_server->isListening()) {
        m_server->close();
        Logger::instance().write("INFO", "FTP: stopped");
    }
}

bool FtpServerEngine::isRunning() const
{
    return m_server && m_server->isListening();
}

quint16 FtpServerEngine::port() const
{
    return m_server ? m_server->serverPort() : 0;
}

void FtpServerEngine::onNewConnection()
{
    while (m_server->hasPendingConnections()) {
        QTcpSocket *rawSocket = m_server->nextPendingConnection();
        auto *socket = qobject_cast<QSslSocket *>(rawSocket);
        if (!socket) {
            delete rawSocket;
            continue;
        }

        QString clientAddr = socket->peerAddress().toString();
        Logger::instance().write("INFO", "FTP: client connected " + clientAddr);
        emit clientConnected(clientAddr);

        auto *session = new FtpSession(socket, m_rootDir, m_authenticator,
                                        m_ftpsEnabled, m_sslConfig, m_options, this);

        connect(session, &FtpSession::closed, this, [this](const QString &addr) {
            Logger::instance().write("INFO", "FTP: client disconnected " + addr);
            emit clientDisconnected(addr);
        });

        connect(session, &FtpSession::loginSucceeded, this,
                [this](const QString &addr, const QString &user) {
                    Logger::instance().write("INFO", "FTP: login succeeded for \"" + user + "\" from " + addr);
                    emit loginSucceeded(addr, user);
                });

        connect(session, &FtpSession::loginFailed, this,
                [this](const QString &addr, const QString &user) {
                    Logger::instance().write("WARN", "FTP: login FAILED for \"" + user + "\" from " + addr);
                    emit loginFailed(addr, user);
                });

        connect(session, &FtpSession::fileTransferred, this,
                [this](const QString &addr, const QString &user, const QString &direction,
                       const QString &fileName, qint64 bytes) {
                    Logger::instance().write("INFO",
                        QString("FTP: %1 %2 by \"%3\" from %4 (%5 bytes)")
                            .arg(direction, fileName, user, addr).arg(bytes));
                    emit fileTransferred(addr, user, direction, fileName, bytes);
                });

        connect(session, &FtpSession::commandLogged, this,
                [](const QString &addr, const QString &line) {
                    Logger::instance().write("DEBUG", "FTP: " + addr + " > " + line);
                });

        connect(session, &FtpSession::tlsEnabled, this, [this](const QString &addr) {
            Logger::instance().write("INFO", "FTP: control channel TLS handshake succeeded for " + addr);
            emit tlsEnabled(addr);
        });

        connect(session, &FtpSession::tlsFailed, this, [this](const QString &addr, const QString &reason) {
            Logger::instance().write("WARN", "FTP: TLS handshake failed for " + addr + " (" + reason + ")");
            emit tlsFailed(addr, reason);
        });
    }
}
