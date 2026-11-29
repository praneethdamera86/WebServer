// HttpRequest.cpp
#include "HttpRequest.h"
#include <QUrl>

HttpRequest HttpRequest::parseHeaderBlock(const QByteArray &headerBlock)
{
    HttpRequest req;

    // Split into lines on \r\n
    QList<QByteArray> lines = headerBlock.split('\n');
    if (lines.isEmpty()) {
        req.parseError = "Empty request";
        return req;
    }

    // --- Request line: METHOD SP REQUEST-URI SP HTTP-VERSION ---
    QByteArray requestLine = lines.first();
    if (requestLine.endsWith('\r'))
        requestLine.chop(1);

    QList<QByteArray> parts = requestLine.split(' ');
    if (parts.size() != 3) {
        req.parseError = "Malformed request line";
        return req;
    }

    req.method = QString::fromLatin1(parts[0]).toUpper();

    QString rawTarget = QString::fromUtf8(parts[1]);
    int qIdx = rawTarget.indexOf('?');
    QString rawPath = (qIdx >= 0) ? rawTarget.left(qIdx) : rawTarget;
    req.queryString = (qIdx >= 0) ? rawTarget.mid(qIdx + 1) : QString();

    // Percent-decode the path safely.
    req.path = QUrl::fromPercentEncoding(rawPath.toUtf8());
    if (req.path.isEmpty())
        req.path = "/";

    req.version = QString::fromLatin1(parts[2]);
    if (!req.version.startsWith("HTTP/")) {
        req.parseError = "Unsupported protocol";
        return req;
    }

    // --- Headers ---
    for (int i = 1; i < lines.size(); ++i) {
        QByteArray line = lines[i];
        if (line.endsWith('\r'))
            line.chop(1);
        if (line.isEmpty())
            continue; // trailing blank line, ignore

        int colon = line.indexOf(':');
        if (colon <= 0)
            continue; // skip malformed header lines rather than failing the whole request

        QString name = QString::fromLatin1(line.left(colon)).trimmed().toLower();
        QString value = QString::fromUtf8(line.mid(colon + 1)).trimmed();
        req.headers.insert(name, value);
    }

    req.isValid = true;
    return req;
}

qint64 HttpRequest::contentLength() const
{
    if (!headers.contains("content-length"))
        return -1;
    bool ok = false;
    qint64 len = headers.value("content-length").toLongLong(&ok);
    return ok ? len : -1;
}

QString HttpRequest::header(const QString &name, const QString &defaultValue) const
{
    return headers.value(name.toLower(), defaultValue);
}
