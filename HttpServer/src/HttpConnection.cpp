// HttpConnection.cpp
#include "HttpConnection.h"
#include <QSet>

HttpConnection::HttpConnection(QTcpSocket *socket, const Router *router, QObject *parent, qint64 maxBodyBytes)
    : QObject(parent), m_socket(socket), m_router(router), m_maxBodyBytes(maxBodyBytes)
{
    m_clientAddress = socket->peerAddress().toString();
    socket->setParent(this);

    connect(socket, &QTcpSocket::readyRead, this, &HttpConnection::onReadyRead);
    connect(socket, &QTcpSocket::disconnected, this, &HttpConnection::onDisconnected);
}

void HttpConnection::onReadyRead()
{
    m_buffer += m_socket->readAll();

    if (m_buffer.size() > kMaxHeaderBytes && !m_headersParsed) {
        sendAndClose(HttpResponse::error(431, "Request headers are too large."), "-", "-");
        return;
    }

    tryProcessBuffer();
}

void HttpConnection::tryProcessBuffer()
{
    if (!m_headersParsed) {
        m_headerEndIndex = m_buffer.indexOf("\r\n\r\n");
        if (m_headerEndIndex < 0)
            return; // headers not fully received yet

        QByteArray headerBlock = m_buffer.left(m_headerEndIndex);
        m_request = HttpRequest::parseHeaderBlock(headerBlock);

        if (!m_request.isValid) {
            sendAndClose(HttpResponse::error(400, "The request could not be parsed: " + m_request.parseError),
                         "-", "-");
            return;
        }

        static const QSet<QString> allowedMethods = {"GET", "POST", "PUT", "DELETE", "HEAD"};
        if (!allowedMethods.contains(m_request.method)) {
            sendAndClose(HttpResponse::error(405, "The HTTP method \"" + m_request.method + "\" is not supported."),
                         m_request.method, m_request.path);
            return;
        }

        m_expectedBodyLength = m_request.contentLength();
        if (m_expectedBodyLength < 0)
            m_expectedBodyLength = 0;

        if (m_expectedBodyLength > m_maxBodyBytes) {
            sendAndClose(HttpResponse::error(413, "The request body exceeds the maximum allowed size."),
                         m_request.method, m_request.path);
            return;
        }

        // Remove the header block (and separator) from the buffer, leaving only body bytes so far.
        m_buffer.remove(0, m_headerEndIndex + 4);
        m_headersParsed = true;
    }

    if (m_buffer.size() < m_expectedBodyLength)
        return; // still waiting for the rest of the body

    m_request.body = m_buffer.left(m_expectedBodyLength);

    HttpResponse response = m_router->dispatch(m_request);
    sendAndClose(response, m_request.method, m_request.path);
}

void HttpConnection::sendAndClose(const HttpResponse &response, const QString &method, const QString &path)
{
    HttpResponse resp = response;
    if (m_router)
        m_router->decorate(resp); // ensures early connection-level errors (413/431/400/405) also get the custom banner/CORS headers

    if (m_socket->state() == QAbstractSocket::ConnectedState) {
        if (method == "HEAD") {
            // HEAD must not include a body, but headers should still reflect it.
            QByteArray headersOnly = resp.toByteArray();
            int split = headersOnly.indexOf("\r\n\r\n");
            if (split >= 0)
                headersOnly.truncate(split + 4);
            m_socket->write(headersOnly);
        } else {
            m_socket->write(resp.toByteArray());
        }
        m_socket->flush();
    }

    emit requestCompleted(m_clientAddress, method, path, resp.statusCode);
    m_socket->disconnectFromHost();
}

void HttpConnection::onDisconnected()
{
    emit connectionClosed(m_clientAddress);
    deleteLater();
}
