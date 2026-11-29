// WebServerEngine.h
// The HTTP/HTTPS server engine: TCP listener + router configuration.
// Framework-agnostic (no QML dependency) so it can be reused for both the
// "WebServer" and "Service Server" instances, and unit-tested independently
// of the GUI layer.
//
// Phase 3: start() opens a plain HTTP listener; startSecure() opens an
// HTTPS listener using Qt's QSslServer, which performs the TLS handshake
// transparently before a connection is ever handed to us - HttpConnection
// itself needs no TLS-awareness at all, since QSslSocket IS-A QTcpSocket.
#pragma once

#include "Router.h"
#include "HttpServerOptions.h"
#include <QObject>
#include <QSslConfiguration>
#include <QTcpServer>

class WebServerEngine : public QObject
{
    Q_OBJECT
public:
    explicit WebServerEngine(QString serverName, QObject *parent = nullptr);
    ~WebServerEngine() override;

    /// Configures banner/default-document/auto-index/CORS/upload-limit; call before start()/startSecure().
    void setOptions(const HttpServerOptions &options) { m_options = options; }
    HttpServerOptions options() const { return m_options; }

    /// Plain HTTP.
    bool start(quint16 port, const QString &rootDir, QString *errorMessage = nullptr);

    /// HTTPS: sslConfiguration must already contain a valid local certificate + private key
    /// (see CertificateManager::loadOrCreate).
    bool startSecure(quint16 port, const QString &rootDir, const QSslConfiguration &sslConfiguration,
                      QString *errorMessage = nullptr);

    void stop();
    bool isRunning() const;
    bool isSecure() const { return m_secure; }
    quint16 port() const;
    QString rootDirectory() const { return m_rootDir; }
    QString serverName() const { return m_serverName; }

signals:
    void requestServed(const QString &clientAddress, const QString &method,
                        const QString &path, int statusCode);
    void clientConnected(const QString &clientAddress);
    void clientDisconnected(const QString &clientAddress);
    void tlsHandshakeFailed(const QString &clientAddress, const QString &reason);

private slots:
    void onNewConnection();

private:
    void configureRoutes();
    bool startInternal(quint16 port, const QString &rootDir, bool secure,
                        const QSslConfiguration &sslConfiguration, QString *errorMessage);
    void acceptSocket(QTcpSocket *socket);

    QString m_serverName;
    QTcpServer *m_server = nullptr; // either a plain QTcpServer or a QSslServer
    bool m_secure = false;
    QString m_rootDir;
    Router m_router;
    HttpServerOptions m_options;
};
