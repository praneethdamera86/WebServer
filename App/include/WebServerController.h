// WebServerController header
#pragma once

#include "WebServerEngine.h"
#include <QObject>
#include <QString>
#include <QVariantMap>

/**
 * @class WebServerController
 * @brief QML-facing adapter around WebServerEngine (Observer pattern: the
 *        engine's signals are translated into the `status` property + Qt
 *        signals that QML bindings react to).
 *
 * The same class is instantiated twice in main.cpp - once as "webServerController"
 * (the primary site) and once as "serviceServerController" (the secondary site) -
 * each owning its own independent WebServerEngine/port/root directory.
 *
 * startServer()'s `options` map accepts (all optional):
 *   useHttps (bool), certPath (string), keyPath (string) - TLS (Phase 3)
 *   serverName (string) - custom "Server:" banner
 *   defaultDocument (string) - index filename, default "index.html"
 *   autoIndex (bool) - directory listing when no default document is present
 *   cors (bool) - permissive Access-Control-Allow-Origin: * on every response
 *   maxUploadMB (number) - PUT upload size limit, default 50
 */
class WebServerController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(bool running READ isRunning NOTIFY statusChanged)
    Q_PROPERTY(bool secure READ isSecure NOTIFY statusChanged)

public:
    explicit WebServerController(const QString &serverName, QObject *parent = nullptr);

    Q_INVOKABLE void startServer(int port, const QString &rootDir, const QVariantMap &options = QVariantMap());
    Q_INVOKABLE void stopServer();

    QString status() const;
    bool isRunning() const;
    bool isSecure() const;

signals:
    void statusChanged();
    void clientConnected(const QString &clientAddress);
    void clientDisconnected(const QString &clientAddress);

private:
    QString m_serverName;
    WebServerEngine m_engine;
    QString m_status;
};
