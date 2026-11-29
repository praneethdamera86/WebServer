// main.cpp - TlsSupport library example
//
// Demonstrates certificate management standalone: generate (or reuse) a
// self-signed certificate, inspect it, and check expiry - the same
// CertificateManager used internally by HttpServer/FtpServer's HTTPS/FTPS
// support, usable on its own by any application that just needs a quick
// local TLS certificate.

#include <CertificateManager.h>
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QSslCertificate>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    QString certPath = QDir::currentPath() + "/example_cert.pem";
    QString keyPath = QDir::currentPath() + "/example_key.pem";

    qInfo() << "Requesting a certificate for CN=example.local ...";
    CertificateManager::Result result = CertificateManager::loadOrCreate(certPath, keyPath, "example.local");

    if (!result.ok) {
        qCritical() << "Failed:" << result.errorMessage;
        return 1;
    }

    qInfo() << (result.wasGenerated ? "Generated a new self-signed certificate." : "Reused an existing valid certificate.");
    qInfo() << "  Certificate file:" << certPath;
    qInfo() << "  Private key file:" << keyPath;
    qInfo() << "  Expires:         " << result.expiryDate.toString(Qt::ISODate);

    // The QSslConfiguration in result.configuration is ready to hand
    // directly to a QSslSocket/QSslServer/HttpsListener - e.g.:
    //   webServerEngine.startSecure(443, "/var/www/html", result.configuration);

    // Calling loadOrCreate again with the same paths reuses the certificate
    // (no new file is generated) as long as it hasn't expired:
    CertificateManager::Result second = CertificateManager::loadOrCreate(certPath, keyPath, "example.local");
    qInfo() << "\nSecond call wasGenerated:" << second.wasGenerated << "(expect false - reused, not regenerated)";

    // Expiry monitoring: logs a WARN via Logger if within 30 days of expiry
    // or already expired. A freshly generated ~825-day certificate won't
    // trigger it, so this call is expected to return false here.
    bool expiring = CertificateManager::checkExpiryAndWarn(certPath, 30);
    qInfo() << "checkExpiryAndWarn (30-day window):" << expiring << "(expect false for a fresh certificate)";

    bool allExpected = result.ok && !second.wasGenerated && !expiring;
    qInfo() << "\nResult:" << (allExpected ? "ALL CHECKS PASSED" : "UNEXPECTED RESULT");
    return allExpected ? 0 : 1;
}
