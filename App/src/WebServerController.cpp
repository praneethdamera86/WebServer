// WebServerController implementation
#include "WebServerController.h"
#include "CertificateManager.h"
#include "Logger.h"

WebServerController::WebServerController(const QString &serverName, QObject *parent)
    : QObject(parent), m_serverName(serverName), m_engine(serverName)
{
    connect(&m_engine, &WebServerEngine::clientConnected,
            this, &WebServerController::clientConnected);
    connect(&m_engine, &WebServerEngine::clientDisconnected,
            this, &WebServerController::clientDisconnected);
    connect(&m_engine, &WebServerEngine::tlsHandshakeFailed, this,
            [this](const QString &addr, const QString &reason) {
                Logger::instance().write("WARN", m_serverName + ": TLS handshake failed from " + addr +
                                          " (" + reason + ")");
            });

    m_status = m_serverName + " stopped";
}

void WebServerController::startServer(int port, const QString &rootDir, const QVariantMap &options)
{
    if (port <= 0 || port > 65535) {
        m_status = m_serverName + " failed to start: invalid port " + QString::number(port);
        Logger::instance().write("ERROR", m_status);
        emit statusChanged();
        return;
    }

    bool useHttps = options.value("useHttps", false).toBool();
    QString certPath = options.value("certPath").toString();
    QString keyPath = options.value("keyPath").toString();

    HttpServerOptions serverOptions;
    serverOptions.serverName = options.value("serverName", serverOptions.serverName).toString();
    serverOptions.defaultDocument = options.value("defaultDocument", serverOptions.defaultDocument).toString();
    serverOptions.autoIndexEnabled = options.value("autoIndex", false).toBool();
    serverOptions.corsEnabled = options.value("cors", false).toBool();
    double maxUploadMB = options.value("maxUploadMB", 50.0).toDouble();
    if (maxUploadMB <= 0) maxUploadMB = 50.0;
    serverOptions.maxUploadBytes = static_cast<qint64>(maxUploadMB * 1024 * 1024);

    if (serverOptions.defaultDocument.trimmed().isEmpty())
        serverOptions.defaultDocument = "index.html";
    if (serverOptions.serverName.trimmed().isEmpty())
        serverOptions.serverName = "CustomWebServer/1.0";

    m_engine.setOptions(serverOptions);

    QString error;
    bool started = false;

    if (useHttps) {
        QString cert = certPath.isEmpty() ? CertificateManager::defaultCertPath() : certPath;
        QString key = keyPath.isEmpty() ? CertificateManager::defaultKeyPath() : keyPath;

        CertificateManager::Result certResult = CertificateManager::loadOrCreate(cert, key, "localhost");
        if (!certResult.ok) {
            m_status = QString("Failed to start %1 on port %2 (TLS certificate error: %3)")
                           .arg(m_serverName).arg(port).arg(certResult.errorMessage);
            emit statusChanged();
            return;
        }

        started = m_engine.startSecure(static_cast<quint16>(port), rootDir, certResult.configuration, &error);
    } else {
        started = m_engine.start(static_cast<quint16>(port), rootDir, &error);
    }

    if (started) {
        m_status = QString("%1 running%2 on port %3")
                       .arg(m_serverName, useHttps ? " (HTTPS)" : "").arg(port);
    } else {
        m_status = QString("Failed to start %1 on port %2 (%3)").arg(m_serverName).arg(port).arg(error);
    }

    emit statusChanged();
}

void WebServerController::stopServer()
{
    if (m_engine.isRunning()) {
        m_engine.stop();
        m_status = m_serverName + " stopped";
        emit statusChanged();
    }
}

QString WebServerController::status() const
{
    return m_status;
}

bool WebServerController::isRunning() const
{
    return m_engine.isRunning();
}

bool WebServerController::isSecure() const
{
    return m_engine.isSecure();
}
