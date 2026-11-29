// HttpRequest.h
// Represents a parsed HTTP/1.1 request (request line + headers + body).
// Single Responsibility: parsing raw bytes into a structured request.
#pragma once

#include <QByteArray>
#include <QMap>
#include <QString>

class HttpRequest
{
public:
    HttpRequest() = default;

    QString method;      // GET, POST, PUT, DELETE, HEAD ...
    QString path;         // decoded path without query string, e.g. "/index.html"
    QString queryString;  // raw query string without leading '?'
    QString version;      // "HTTP/1.1"
    QMap<QString, QString> headers; // lower-cased header names -> values
    QByteArray body;

    bool isValid = false;
    QString parseError;

    /**
     * @brief Parse the request line + headers from a raw header block
     *        (everything up to, but not including, the blank line "\r\n\r\n").
     * @return true if the request line + headers were well-formed.
     */
    static HttpRequest parseHeaderBlock(const QByteArray &headerBlock);

    /// Convenience accessor, returns -1 if the header is missing or invalid.
    qint64 contentLength() const;

    /// Header lookup is case-insensitive per RFC 7230.
    QString header(const QString &name, const QString &defaultValue = QString()) const;
};
