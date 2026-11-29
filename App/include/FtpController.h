// FtpController header
//
// Thin QML-facing wrapper around FtpServerEngine, mirroring
// WebServerController's shape. Wires the engine's authenticator to
// DbManager::authenticate() via the shared UserListModel so FTP logins use
// the same account database as the "User Management" tab (and honor its
// "Authentication Enabled" switch).
//
// startServer()'s `options` map accepts (all optional):
//   useFtps (bool), certPath (string), keyPath (string) - FTPS (Phase 3)
//   welcomeBanner (string) - custom 220 greeting
//   passivePortMin / passivePortMax (number) - confine PASV data ports to a range
#pragma once

#include "FtpServerEngine.h"
#include <QObject>
#include <QString>
#include <QVariantMap>
#include <functional>

class FtpController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(bool running READ isRunning NOTIFY statusChanged)
    Q_PROPERTY(bool ftpsEnabled READ isFtpsEnabled NOTIFY statusChanged)

public:
    explicit FtpController(QObject *parent = nullptr);

    void setAuthenticator(std::function<bool(const QString &, const QString &)> authenticator);

    Q_INVOKABLE void startServer(int port, const QString &rootDir, const QVariantMap &options = QVariantMap());
    Q_INVOKABLE void stopServer();

    QString status() const;
    bool isRunning() const;
    bool isFtpsEnabled() const;

signals:
    void statusChanged();

private:
    FtpServerEngine m_engine;
    QString m_status;
};
