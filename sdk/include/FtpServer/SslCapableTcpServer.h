// SslCapableTcpServer.h
// A QTcpServer whose accepted connections are always QSslSocket objects -
// but not yet encrypted. Since QSslSocket behaves exactly like a normal
// QTcpSocket until startServerEncryption()/startClientEncryption() is
// explicitly called, this gives us FTP's "explicit FTPS" pattern: a
// connection starts out in plain text (so USER/PASS-less commands and the
// AUTH TLS command itself can be exchanged), and only becomes encrypted
// once the client asks for it - unlike HTTPS, where QSslServer encrypts
// every connection immediately.
#pragma once

#include <QSslSocket>
#include <QTcpServer>

class SslCapableTcpServer : public QTcpServer
{
    Q_OBJECT
protected:
    void incomingConnection(qintptr handle) override
    {
        auto *socket = new QSslSocket(this);
        if (socket->setSocketDescriptor(handle))
            addPendingConnection(socket);
        else
            delete socket;
    }
};
