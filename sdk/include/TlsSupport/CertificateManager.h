// CertificateManager.h
// Loads an existing X.509 certificate/key pair for TLS, or generates a
// self-signed one on first run so HTTPS/FTPS work out of the box without
// requiring the operator to already have a certificate. Also provides the
// "certificate expiry alert" monitoring called for in the SSS.
#pragma once

#include <QSslConfiguration>
#include <QString>
#include <QDateTime>

class CertificateManager
{
public:
    struct Result
    {
        bool ok = false;
        QString errorMessage;
        QSslConfiguration configuration;
        QDateTime expiryDate;
        bool wasGenerated = false; // true if a brand-new self-signed cert was created this call
    };

    /// Loads certPath/keyPath (PEM) if both exist and the certificate is
    /// still valid; otherwise generates a new 2048-bit RSA self-signed
    /// certificate (via the system `openssl` CLI) at those paths, valid for
    /// ~825 days. The returned QSslConfiguration is ready to hand to
    /// QSslServer::setSslConfiguration() or a QSslSocket.
    static Result loadOrCreate(const QString &certPath, const QString &keyPath,
                                const QString &commonName = "localhost");

    /// Logs a WARN (via Logger) if the certificate at certPath expires
    /// within `warnDays` days or has already expired. Returns true if a
    /// warning was logged.
    static bool checkExpiryAndWarn(const QString &certPath, int warnDays = 30);

    /// Default on-disk locations for the auto-generated certificate,
    /// rooted under the app's writable data directory.
    static QString defaultCertPath();
    static QString defaultKeyPath();

private:
    static bool generateSelfSigned(const QString &certPath, const QString &keyPath,
                                    const QString &commonName, QString *errorMessage);
};
