// FtpController implementation
#include "FtpController.h"
#include "CertificateManager.h"
#include "Logger.h"

FtpController::FtpController(QObject *parent)
    : QObject(parent)
{
    m_status = "FTP Server stopped";

    connect(&m_engine, &FtpServerEngine::tlsFailed, this,
            [this](const QString &addr, const QString &reason) {
                Logger::instance().write("WARN", "FTP: TLS failed for " + addr + " (" + reason + ")");
            });
}

void FtpController::setAuthenticator(std::function<bool(const QString &, const QString &)> authenticator)
{
    m_engine.setAuthenticator(std::move(authenticator));
}

void FtpController::startServer(int port, const QString &rootDir, const QVariantMap &options)
{
    if (port <= 0 || port > 65535) {
        m_status = "FTP Server failed to start: invalid port " + QString::number(port);
        Logger::instance().write("ERROR", m_status);
        emit statusChanged();
        return;
    }

    bool useFtps = options.value("useFtps", false).toBool();
    QString certPath = options.value("certPath").toString();
    QString keyPath = options.value("keyPath").toString();

    FtpServerOptions ftpOptions;
    ftpOptions.welcomeBanner = options.value("welcomeBanner", ftpOptions.welcomeBanner).toString();
    if (ftpOptions.welcomeBanner.trimmed().isEmpty())
        ftpOptions.welcomeBanner = "Custom FTP Server ready.";
    ftpOptions.passivePortMin = static_cast<quint16>(options.value("passivePortMin", 0).toUInt());
    ftpOptions.passivePortMax = static_cast<quint16>(options.value("passivePortMax", 0).toUInt());
    m_engine.setOptions(ftpOptions);

    if (useFtps) {
        QString cert = certPath.isEmpty() ? CertificateManager::defaultCertPath() : certPath;
        QString key = keyPath.isEmpty() ? CertificateManager::defaultKeyPath() : keyPath;

        CertificateManager::Result certResult = CertificateManager::loadOrCreate(cert, key, "localhost");
        if (!certResult.ok) {
            m_status = "Failed to start FTP Server (TLS certificate error: " + certResult.errorMessage + ")";
            emit statusChanged();
            return;
        }

        m_engine.setFtpsEnabled(true, certResult.configuration);
    } else {
        m_engine.setFtpsEnabled(false);
    }

    QString error;
    if (m_engine.start(static_cast<quint16>(port), rootDir, &error)) {
        m_status = QString("FTP running on port %1%2").arg(port).arg(useFtps ? " (FTPS available via AUTH TLS)" : "");
    } else {
        m_status = QString("Failed to start FTP Server on port %1 (%2)").arg(port).arg(error);
    }

    emit statusChanged();
}

void FtpController::stopServer()
{
    if (m_engine.isRunning()) {
        m_engine.stop();
        m_status = "FTP Server stopped";
        emit statusChanged();
    }
}

QString FtpController::status() const
{
    return m_status;
}

bool FtpController::isRunning() const
{
    return m_engine.isRunning();
}

bool FtpController::isFtpsEnabled() const
{
    return m_engine.isFtpsEnabled();
}
