// HttpResponse.h
// Builds a well-formed HTTP/1.1 response.
// Factory Method style helpers (ok/error/redirect) keep call sites terse.
#pragma once

#include <QByteArray>
#include <QMap>
#include <QString>

class HttpResponse
{
public:
    HttpResponse() = default;
    explicit HttpResponse(int statusCode);

    int statusCode = 200;
    QMap<QString, QString> headers;
    QByteArray body;

    void setHeader(const QString &name, const QString &value);
    void setBody(const QByteArray &content, const QString &contentType = "text/plain; charset=utf-8");

    /// Serializes status line + headers + body into raw bytes ready to write to a socket.
    QByteArray toByteArray() const;

    /// Human readable reason phrase for a status code (e.g. 404 -> "Not Found").
    static QString reasonPhrase(int statusCode);

    // --- Convenience factories -------------------------------------------------
    static HttpResponse ok(const QByteArray &content, const QString &contentType = "text/html; charset=utf-8");
    static HttpResponse created(const QByteArray &content = QByteArray(), const QString &contentType = "text/plain; charset=utf-8");
    static HttpResponse noContent();
    static HttpResponse error(int statusCode, const QString &message);
    static HttpResponse json(int statusCode, const QByteArray &jsonBody);
};
