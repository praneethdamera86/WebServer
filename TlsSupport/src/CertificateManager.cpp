// CertificateManager.cpp
#include "CertificateManager.h"
#include "Logger.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QSslCertificate>
#include <QSslKey>
#include <QStandardPaths>

QString CertificateManager::defaultCertPath()
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(dir).filePath("certs/server.crt");
}

QString CertificateManager::defaultKeyPath()
{
    QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(dir).filePath("certs/server.key");
}

bool CertificateManager::generateSelfSigned(const QString &certPath, const QString &keyPath,
                                             const QString &commonName, QString *errorMessage)
{
    QDir().mkpath(QFileInfo(certPath).absolutePath());
    QDir().mkpath(QFileInfo(keyPath).absolutePath());

    QProcess proc;
    QStringList args = {
        "req", "-x509",
        "-newkey", "rsa:2048",
        "-keyout", keyPath,
        "-out", certPath,
        "-days", "825",
        "-nodes",              // no passphrase - the server must be able to start unattended
        "-subj", "/CN=" + commonName,
    };

    proc.start("openssl", args);
    if (!proc.waitForStarted(5000)) {
        if (errorMessage) *errorMessage = "Could not launch the 'openssl' command line tool.";
        return false;
    }
    if (!proc.waitForFinished(15000)) {
        if (errorMessage) *errorMessage = "Timed out generating a self-signed certificate.";
        return false;
    }
    if (proc.exitCode() != 0) {
        if (errorMessage) *errorMessage = "openssl failed: " + QString::fromUtf8(proc.readAllStandardError());
        return false;
    }

    return true;
}

CertificateManager::Result CertificateManager::loadOrCreate(const QString &certPath, const QString &keyPath,
                                                              const QString &commonName)
{
    Result result;

    bool needsGeneration = !QFile::exists(certPath) || !QFile::exists(keyPath);

    if (!needsGeneration) {
        QFile certFile(certPath);
        if (certFile.open(QIODevice::ReadOnly)) {
            QSslCertificate existing(certFile.readAll(), QSsl::Pem);
            if (existing.isNull() || existing.expiryDate() <= QDateTime::currentDateTime())
                needsGeneration = true; // missing/expired - replace it
        } else {
            needsGeneration = true;
        }
    }

    if (needsGeneration) {
        QString genError;
        if (!generateSelfSigned(certPath, keyPath, commonName, &genError)) {
            result.ok = false;
            result.errorMessage = genError;
            Logger::instance().write("ERROR", "TLS: certificate generation failed: " + genError);
            return result;
        }
        result.wasGenerated = true;
        Logger::instance().write("INFO", "TLS: generated a new self-signed certificate at " + certPath);
    }

    QFile certFile(certPath);
    QFile keyFile(keyPath);
    if (!certFile.open(QIODevice::ReadOnly) || !keyFile.open(QIODevice::ReadOnly)) {
        result.ok = false;
        result.errorMessage = "Could not read the certificate/key files.";
        return result;
    }

    QSslCertificate cert(certFile.readAll(), QSsl::Pem);
    QSslKey key(keyFile.readAll(), QSsl::Rsa, QSsl::Pem, QSsl::PrivateKey);

    if (cert.isNull() || key.isNull()) {
        result.ok = false;
        result.errorMessage = "The certificate or private key is invalid.";
        Logger::instance().write("ERROR", "TLS: " + result.errorMessage);
        return result;
    }

    QSslConfiguration config = QSslConfiguration::defaultConfiguration();
    config.setLocalCertificate(cert);
    config.setPrivateKey(key);

    // This is a standard public HTTPS/FTPS server, not mutual-TLS - never
    // request a client certificate. (QSslConfiguration::defaultConfiguration()
    // otherwise causes QSslServer to send a CertificateRequest, which then
    // stalls real-world clients that don't present one.)
    config.setPeerVerifyMode(QSslSocket::VerifyNone);

    // Per the SSS's Phase 3 design decision ("Enforce TLS 1.3 only"). TLS 1.3's
    // cipher suites are all modern AEAD ciphers, so restricting the protocol
    // version here also satisfies "enforce strong ciphers, prevent downgrade
    // attacks" without needing a separate manually-maintained cipher string.
    config.setProtocol(QSsl::TlsV1_3OrLater);

    result.ok = true;
    result.configuration = config;
    result.expiryDate = cert.expiryDate();

    checkExpiryAndWarn(certPath);

    return result;
}

bool CertificateManager::checkExpiryAndWarn(const QString &certPath, int warnDays)
{
    QFile certFile(certPath);
    if (!certFile.open(QIODevice::ReadOnly))
        return false;

    QSslCertificate cert(certFile.readAll(), QSsl::Pem);
    if (cert.isNull())
        return false;

    QDateTime expiry = cert.expiryDate();
    QDateTime now = QDateTime::currentDateTime();

    if (expiry <= now) {
        Logger::instance().write("WARN", "TLS: certificate at " + certPath + " has EXPIRED (" +
                                  expiry.toString(Qt::ISODate) + "). Replace it before clients will connect.");
        return true;
    }

    if (now.daysTo(expiry) <= warnDays) {
        Logger::instance().write("WARN", "TLS: certificate at " + certPath + " expires soon (" +
                                  expiry.toString(Qt::ISODate) + ").");
        return true;
    }

    return false;
}
