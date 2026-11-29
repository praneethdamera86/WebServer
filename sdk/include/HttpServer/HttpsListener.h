// HttpsListener.h
// A QTcpServer that terminates TLS itself before handing a connection to
// the application. This Qt 6.4.2 build's QSslServer (and the standard
// addPendingConnection()-from-a-deferred-signal pattern) was found by
// direct testing to have broken timing: newConnection() fires immediately
// after incomingConnection() returns - NOT when addPendingConnection() is
// later called from the encrypted() signal handler, which is too late for
// TLS since the handshake hasn't happened yet at accept time. So instead of
// fighting the pending-connection queue, this class bypasses it: it emits
// its own connectionReady(QSslSocket*) signal directly once a connection's
// TLS handshake has actually completed.
#pragma once

#include <QSslConfiguration>
#include <QSslSocket>
#include <QTcpServer>

class HttpsListener : public QTcpServer
{
    Q_OBJECT
public:
    void setSslConfiguration(const QSslConfiguration &config) { m_sslConfig = config; }

signals:
    void connectionReady(QSslSocket *socket);
    void tlsHandshakeFailed(const QString &clientAddress, const QString &reason);

protected:
    void incomingConnection(qintptr handle) override
    {
        auto *socket = new QSslSocket(this);
        if (!socket->setSocketDescriptor(handle)) {
            delete socket;
            return;
        }

        socket->setSslConfiguration(m_sslConfig);

        connect(socket, &QSslSocket::encrypted, this, [this, socket]() {
            emit connectionReady(socket);
        });

        connect(socket, &QSslSocket::errorOccurred, this,
                [this, socket](QAbstractSocket::SocketError) {
                    emit tlsHandshakeFailed(socket->peerAddress().toString(), socket->errorString());
                    socket->deleteLater();
                });

        socket->startServerEncryption();
    }

private:
    QSslConfiguration m_sslConfig;
};
