// HttpConnection.h
// Wraps one accepted QTcpSocket: buffers incoming bytes, parses the request
// once headers (and body, if any) are fully received, dispatches it via the
// Router, writes the response, and logs the transaction.
#pragma once

#include "HttpRequest.h"
#include "Router.h"
#include <QObject>
#include <QTcpSocket>

class HttpConnection : public QObject
{
    Q_OBJECT
public:
    explicit HttpConnection(QTcpSocket *socket, const Router *router, QObject *parent = nullptr,
                             qint64 maxBodyBytes = 50LL * 1024 * 1024);

signals:
    /// Emitted after a request has been fully handled (for access logging / GUI updates).
    void requestCompleted(const QString &clientAddress, const QString &method,
                           const QString &path, int statusCode);
    void connectionClosed(const QString &clientAddress);

private slots:
    void onReadyRead();
    void onDisconnected();

private:
    void tryProcessBuffer();
    void sendAndClose(const HttpResponse &response, const QString &method, const QString &path);

    static constexpr qint64 kMaxHeaderBytes = 64 * 1024;        // 64 KB

    QTcpSocket *m_socket;
    const Router *m_router;
    qint64 m_maxBodyBytes;
    QByteArray m_buffer;
    QString m_clientAddress;
    bool m_headersParsed = false;
    HttpRequest m_request;
    qint64 m_expectedBodyLength = 0;
    int m_headerEndIndex = -1;
};
