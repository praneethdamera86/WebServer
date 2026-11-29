// HttpResponse.cpp
#include "HttpResponse.h"
#include <QDateTime>
#include <QLocale>

HttpResponse::HttpResponse(int statusCode)
    : statusCode(statusCode)
{
}

void HttpResponse::setHeader(const QString &name, const QString &value)
{
    headers.insert(name, value);
}

void HttpResponse::setBody(const QByteArray &content, const QString &contentType)
{
    body = content;
    headers.insert("Content-Type", contentType);
    headers.insert("Content-Length", QString::number(body.size()));
}

QString HttpResponse::reasonPhrase(int statusCode)
{
    switch (statusCode) {
    case 200: return "OK";
    case 201: return "Created";
    case 204: return "No Content";
    case 301: return "Moved Permanently";
    case 302: return "Found";
    case 400: return "Bad Request";
    case 401: return "Unauthorized";
    case 403: return "Forbidden";
    case 404: return "Not Found";
    case 405: return "Method Not Allowed";
    case 409: return "Conflict";
    case 413: return "Payload Too Large";
    case 414: return "URI Too Long";
    case 431: return "Request Header Fields Too Large";
    case 500: return "Internal Server Error";
    case 501: return "Not Implemented";
    case 505: return "HTTP Version Not Supported";
    default:  return "Unknown";
    }
}

QByteArray HttpResponse::toByteArray() const
{
    QByteArray out;
    out += "HTTP/1.1 " + QByteArray::number(statusCode) + " " +
           reasonPhrase(statusCode).toLatin1() + "\r\n";

    out += "Date: " + QLocale::c().toString(QDateTime::currentDateTimeUtc(),
                                             "ddd, dd MMM yyyy HH:mm:ss 'GMT'").toLatin1() + "\r\n";
    if (!headers.contains("Server"))
        out += "Server: CustomWebServer/1.0\r\n";
    out += "Connection: close\r\n";

    for (auto it = headers.constBegin(); it != headers.constEnd(); ++it)
        out += it.key().toLatin1() + ": " + it.value().toUtf8() + "\r\n";

    if (!headers.contains("Content-Length"))
        out += "Content-Length: " + QByteArray::number(body.size()) + "\r\n";

    out += "\r\n";
    out += body;
    return out;
}

HttpResponse HttpResponse::ok(const QByteArray &content, const QString &contentType)
{
    HttpResponse resp(200);
    resp.setBody(content, contentType);
    return resp;
}

HttpResponse HttpResponse::created(const QByteArray &content, const QString &contentType)
{
    HttpResponse resp(201);
    resp.setBody(content, contentType);
    return resp;
}

HttpResponse HttpResponse::noContent()
{
    HttpResponse resp(204);
    resp.headers.insert("Content-Length", "0");
    return resp;
}

HttpResponse HttpResponse::error(int statusCode, const QString &message)
{
    HttpResponse resp(statusCode);
    QByteArray html = "<!DOCTYPE html><html><head><title>" +
        QByteArray::number(statusCode) + " " + reasonPhrase(statusCode).toUtf8() +
        "</title></head><body style=\"font-family:sans-serif;background:#0d1117;color:#e6edf3;"
        "display:flex;align-items:center;justify-content:center;height:100vh;margin:0;\">"
        "<div style=\"text-align:center;\"><h1 style=\"color:#f85149;\">" +
        QByteArray::number(statusCode) + " " + reasonPhrase(statusCode).toUtf8() + "</h1>"
        "<p>" + message.toUtf8() + "</p></div></body></html>";
    resp.setBody(html, "text/html; charset=utf-8");
    return resp;
}

HttpResponse HttpResponse::json(int statusCode, const QByteArray &jsonBody)
{
    HttpResponse resp(statusCode);
    resp.setBody(jsonBody, "application/json; charset=utf-8");
    return resp;
}
