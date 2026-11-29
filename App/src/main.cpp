// main.cpp entry point

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QStandardPaths>
#include <QDir>

#include "WebServerController.h"
#include "FtpController.h"
#include "UserListModel.h"
#include "Logger.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName("WebServer App");
    QGuiApplication::setOrganizationName("WebServer");

    // Store the SQLite user database in a proper per-user app data location
    // rather than the current working directory.
    QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    QString dbPath = QDir(dataDir).filePath("webserver_users.db");

    QQmlApplicationEngine engine;

    WebServerController webServerController("WebServer");
    WebServerController serviceServerController("Service Server");
    FtpController ftpController;
    UserListModel userModel(dbPath);

    // FTP logins are validated against the same account database as the
    // "User Management" tab (honoring each account's Authentication Enabled switch).
    ftpController.setAuthenticator([&userModel](const QString &username, const QString &password) {
        return userModel.authenticate(username, password);
    });

    QQmlContext *ctx = engine.rootContext();
    ctx->setContextProperty("webServerController", &webServerController);
    ctx->setContextProperty("serviceServerController", &serviceServerController);
    ctx->setContextProperty("ftpController", &ftpController);
    ctx->setContextProperty("userModel", &userModel);
    ctx->setContextProperty("userController", &userModel); // same instance, invokable CRUD surface

    qmlRegisterSingletonType(QUrl("qrc:/qml_common/Theme.qml"), "Theme", 1, 0, "Theme");

    engine.load(QUrl("qrc:/qml/MainWindow.qml"));
    if (engine.rootObjects().isEmpty()) {
        Logger::instance().write("ERROR", "Failed to load MainWindow.qml - application will exit.");
        return -1;
    }

    return app.exec();
}
