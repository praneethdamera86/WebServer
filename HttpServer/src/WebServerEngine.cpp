// WebServerEngine.cpp
#include "WebServerEngine.h"
#include "HttpConnection.h"
#include "StaticFileHandler.h"
#include "HttpsListener.h"
#include "Logger.h"

#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>

WebServerEngine::WebServerEngine(QString serverName, QObject *parent)
    : QObject(parent), m_serverName(std::move(serverName))
{
}

WebServerEngine::~WebServerEngine()
{
    delete m_server;
}

void WebServerEngine::configureRoutes()
{
    // GET /api/status -> small JSON health-check endpoint (demonstrates routing
    // to a handler other than the static file handler).
    m_router.addRoute("GET", "/api/status", [this](const HttpRequest &) {
        QJsonObject obj;
        obj["server"] = m_serverName;
        obj["serverBanner"] = m_options.serverName;
        obj["status"] = "running";
        obj["secure"] = m_secure;
        obj["port"] = m_server ? m_server->serverPort() : 0;
        obj["rootDirectory"] = m_rootDir;
        obj["defaultDocument"] = m_options.defaultDocument;
        obj["autoIndex"] = m_options.autoIndexEnabled;
        obj["cors"] = m_options.corsEnabled;
        obj["maxUploadBytes"] = m_options.maxUploadBytes;
        return HttpResponse::json(200, QJsonDocument(obj).toJson(QJsonDocument::Compact));
    });

    // POST /api/echo -> reflects the request body back as JSON (sample dynamic route).
    m_router.addRoute("POST", "/api/echo", [](const HttpRequest &req) {
        QJsonObject obj;
        obj["receivedBytes"] = req.body.size();
        obj["contentType"] = req.header("content-type");
        obj["body"] = QString::fromUtf8(req.body);
        return HttpResponse::json(200, QJsonDocument(obj).toJson(QJsonDocument::Compact));
    });

    // Default handler: GET/HEAD serve static files (honoring the configured
    // default document / auto-index), PUT uploads, DELETE removes.
    m_router.setDefaultHandler([this](const HttpRequest &req) {
        if (req.method == "GET")
            return StaticFileHandler::serve(m_rootDir, req.path, true, m_options.defaultDocument, m_options.autoIndexEnabled);
        if (req.method == "HEAD")
            return StaticFileHandler::serve(m_rootDir, req.path, false, m_options.defaultDocument, m_options.autoIndexEnabled);
        if (req.method == "PUT")
            return StaticFileHandler::store(m_rootDir, req.path, req.body);
        if (req.method == "DELETE")
            return StaticFileHandler::remove(m_rootDir, req.path);

        return HttpResponse::error(405, "The HTTP method \"" + req.method + "\" is not supported.");
    });

    // Cross-cutting response decorations: custom Server banner, and CORS
    // headers when enabled - applied uniformly to every response, including
    // error pages and the API routes above.
    m_router.setResponseDecorator([this](HttpResponse &response) {
        response.setHeader("Server", m_options.serverName);
        if (m_options.corsEnabled) {
            response.setHeader("Access-Control-Allow-Origin", "*");
            response.setHeader("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, HEAD, OPTIONS");
            response.setHeader("Access-Control-Allow-Headers", "*");
        }
    });
}

bool WebServerEngine::start(quint16 port, const QString &rootDir, QString *errorMessage)
{
    return startInternal(port, rootDir, false, QSslConfiguration(), errorMessage);
}

bool WebServerEngine::startSecure(quint16 port, const QString &rootDir,
                                   const QSslConfiguration &sslConfiguration, QString *errorMessage)
{
    return startInternal(port, rootDir, true, sslConfiguration, errorMessage);
}

bool WebServerEngine::startInternal(quint16 port, const QString &rootDir, bool secure,
                                     const QSslConfiguration &sslConfiguration, QString *errorMessage)
{
    if (m_server && m_server->isListening())
        stop();
    delete m_server;
    m_server = nullptr;

    m_rootDir = rootDir;
    m_secure = secure;
    configureRoutes();

    if (secure) {
        auto *httpsServer = new HttpsListener();
        httpsServer->setParent(this);
        httpsServer->setSslConfiguration(sslConfiguration);

        // HTTPS bypasses the plain newConnection()/pending-queue path entirely -
        // connectionReady() only fires once a connection's TLS handshake has
        // actually completed (see HttpsListener for why).
        connect(httpsServer, &HttpsListener::connectionReady, this,
                [this](QSslSocket *socket) { acceptSocket(socket); });

        connect(httpsServer, &HttpsListener::tlsHandshakeFailed, this,
                [this](const QString &addr, const QString &reason) {
                    Logger::instance().write("WARN", m_serverName + ": TLS handshake failed from " + addr +
                                              ": " + reason);
                    emit tlsHandshakeFailed(addr, reason);
                });

        m_server = httpsServer;
    } else {
        m_server = new QTcpServer(this);
        connect(m_server, &QTcpServer::newConnection, this, &WebServerEngine::onNewConnection);
    }

    if (!m_server->listen(QHostAddress::Any, port)) {
        QString err = m_server->errorString();
        if (errorMessage) *errorMessage = err;
        Logger::instance().write("ERROR", m_serverName + ": failed to bind port " +
                                  QString::number(port) + " (" + err + ")");
        return false;
    }

    Logger::instance().write("INFO", m_serverName + (secure ? ": listening (HTTPS) on port " : ": listening on port ") +
                              QString::number(port) + ", serving " + rootDir);
    return true;
}

void WebServerEngine::stop()
{
    if (m_server && m_server->isListening()) {
        m_server->close();
        Logger::instance().write("INFO", m_serverName + ": stopped");
    }
}

bool WebServerEngine::isRunning() const
{
    return m_server && m_server->isListening();
}

quint16 WebServerEngine::port() const
{
    return m_server ? m_server->serverPort() : 0;
}

void WebServerEngine::onNewConnection()
{
    // Plain HTTP path only (HTTPS uses HttpsListener::connectionReady instead).
    while (m_server->hasPendingConnections()) {
        QTcpSocket *socket = m_server->nextPendingConnection();
        if (socket)
            acceptSocket(socket);
    }
}

void WebServerEngine::acceptSocket(QTcpSocket *socket)
{
    QString clientAddr = socket->peerAddress().toString();
    Logger::instance().write("INFO", m_serverName + ": client connected " + clientAddr +
                              (m_secure ? " (TLS)" : ""));
    emit clientConnected(clientAddr);

    auto *connection = new HttpConnection(socket, &m_router, this, m_options.maxUploadBytes);

    connect(connection, &HttpConnection::requestCompleted, this,
            [this](const QString &addr, const QString &method, const QString &path, int status) {
                Logger::instance().write("INFO",
                    QString("%1: %2 %3 %4 -> %5").arg(m_serverName, addr, method, path).arg(status));
                emit requestServed(addr, method, path, status);
            });

    connect(connection, &HttpConnection::connectionClosed, this,
            [this](const QString &addr) {
                Logger::instance().write("INFO", m_serverName + ": client disconnected " + addr);
                emit clientDisconnected(addr);
            });
}
