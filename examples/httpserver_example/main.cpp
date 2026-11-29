// main.cpp - HttpServer library example
//
// Demonstrates embedding the HTTP engine in a host application: configure
// options, start it, and serve requests - using only the public
// WebServerEngine/HttpServerOptions API, exactly as App/WebServerController
// does internally. To prove it actually works without requiring an
// external tool like curl, this example uses Qt's own QNetworkAccessManager
// to make real HTTP requests against the server it just started, in the
// same process, and reports pass/fail.

#include <WebServerEngine.h>
#include <HttpServerOptions.h>
#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QEventLoop>
#include <QTimer>

static QNetworkReply *blockingGet(QNetworkAccessManager &nam, const QUrl &url)
{
    QNetworkReply *reply = nam.get(QNetworkRequest(url));
    QEventLoop loop;
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();
    return reply;
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    // --- 1. Prepare a small site to serve ---
    QString root = QDir::currentPath() + "/example_www";
    QDir().mkpath(root);
    QFile indexFile(root + "/index.html");
    indexFile.open(QIODevice::WriteOnly | QIODevice::Truncate);
    indexFile.write("<h1>Hello from the embedded HttpServer library</h1>");
    indexFile.close();

    // --- 2. Configure and start the engine ---
    WebServerEngine engine("EmbeddedExample");

    HttpServerOptions options;
    options.serverName = "MyHostApp/1.0";  // custom Server: banner
    options.corsEnabled = true;             // Access-Control-Allow-Origin: *
    options.autoIndexEnabled = true;        // directory listing where no index.html exists
    engine.setOptions(options);

    QString error;
    quint16 port = 18099;
    if (!engine.start(port, root, &error)) {
        qCritical() << "Failed to start:" << error;
        return 1;
    }
    qInfo() << "Serving" << root << "on port" << port;

    // --- 3. Self-test with a real in-process HTTP client ---
    QNetworkAccessManager nam;
    bool allPassed = true;

    {
        auto *reply = blockingGet(nam, QUrl(QString("http://127.0.0.1:%1/").arg(port)));
        int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        QByteArray body = reply->readAll();
        QString banner = reply->rawHeader("Server");
        bool pass = (status == 200) && body.contains("Hello from the embedded") && banner == options.serverName;
        qInfo() << "GET / ->" << status << "banner=" << banner << (pass ? "PASS" : "FAIL");
        allPassed &= pass;
        reply->deleteLater();
    }
    {
        auto *reply = blockingGet(nam, QUrl(QString("http://127.0.0.1:%1/api/status").arg(port)));
        int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        QByteArray body = reply->readAll();
        bool pass = (status == 200) && body.contains("\"status\":\"running\"");
        qInfo() << "GET /api/status ->" << status << body << (pass ? "PASS" : "FAIL");
        allPassed &= pass;
        reply->deleteLater();
    }
    {
        auto *reply = blockingGet(nam, QUrl(QString("http://127.0.0.1:%1/does-not-exist.html").arg(port)));
        int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        bool pass = (status == 404);
        qInfo() << "GET /does-not-exist.html ->" << status << (pass ? "PASS" : "FAIL");
        allPassed &= pass;
        reply->deleteLater();
    }

    engine.stop();
    qInfo() << "\nResult:" << (allPassed ? "ALL CHECKS PASSED" : "SOME CHECKS FAILED");
    return allPassed ? 0 : 1;
}
