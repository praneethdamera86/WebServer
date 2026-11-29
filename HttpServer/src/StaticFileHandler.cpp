// StaticFileHandler.cpp
#include "StaticFileHandler.h"
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QUrl>

QString StaticFileHandler::resolveSafePath(const QString &rootDir, const QString &urlPath)
{
    QDir root(rootDir);
    QString cleanRoot = root.absolutePath();

    // Strip leading slashes so QDir::filePath treats it as relative.
    QString relative = urlPath;
    while (relative.startsWith('/'))
        relative.remove(0, 1);

    QString candidate = QDir::cleanPath(root.absoluteFilePath(relative));

    // The resolved path must stay within the root directory.
    if (candidate != cleanRoot && !candidate.startsWith(cleanRoot + "/"))
        return QString(); // traversal attempt (e.g. "../../etc/passwd")

    return candidate;
}

QString StaticFileHandler::mimeTypeForFile(const QString &filePath)
{
    static const QMap<QString, QString> mimeTypes = {
        {"html", "text/html; charset=utf-8"}, {"htm",  "text/html; charset=utf-8"},
        {"css",  "text/css; charset=utf-8"},  {"js",   "application/javascript; charset=utf-8"},
        {"mjs",  "application/javascript; charset=utf-8"},
        {"json", "application/json; charset=utf-8"},
        {"txt",  "text/plain; charset=utf-8"},{"xml",  "application/xml; charset=utf-8"},
        {"csv",  "text/csv; charset=utf-8"},
        {"png",  "image/png"}, {"jpg", "image/jpeg"}, {"jpeg", "image/jpeg"},
        {"gif",  "image/gif"}, {"svg", "image/svg+xml"}, {"ico", "image/x-icon"},
        {"webp", "image/webp"},
        {"woff", "font/woff"}, {"woff2","font/woff2"}, {"ttf",  "font/ttf"}, {"otf", "font/otf"},
        {"pdf",  "application/pdf"},
        {"mp4",  "video/mp4"}, {"webm", "video/webm"},
        {"mp3",  "audio/mpeg"}, {"wav",  "audio/wav"},
        {"wasm", "application/wasm"},
        {"zip",  "application/zip"},
    };

    QString ext = QFileInfo(filePath).suffix().toLower();
    return mimeTypes.value(ext, "application/octet-stream");
}

HttpResponse StaticFileHandler::notFoundResponse(const QString &rootDir, const QString &message)
{
    QFileInfo custom(QDir(rootDir).filePath("404.html"));
    if (custom.exists() && custom.isFile()) {
        QFile file(custom.absoluteFilePath());
        if (file.open(QIODevice::ReadOnly)) {
            HttpResponse resp(404);
            resp.setBody(file.readAll(), "text/html; charset=utf-8");
            return resp;
        }
    }
    return HttpResponse::error(404, message);
}

QByteArray StaticFileHandler::generateDirectoryListing(const QString &realDirPath, const QString &urlPath)
{
    QString displayPath = urlPath.isEmpty() ? "/" : urlPath;
    if (!displayPath.endsWith('/'))
        displayPath += '/';

    QString html;
    html += "<!DOCTYPE html><html><head><meta charset=\"utf-8\"><title>Index of " + displayPath.toHtmlEscaped() +
            "</title><style>"
            "body{font-family:-apple-system,Segoe UI,sans-serif;background:#0d1117;color:#e6edf3;padding:2rem;}"
            "h1{font-size:1.2rem;border-bottom:1px solid #30363d;padding-bottom:0.6rem;}"
            "table{width:100%;border-collapse:collapse;margin-top:1rem;}"
            "td,th{text-align:left;padding:0.35rem 0.6rem;}"
            "th{color:#8b949e;font-weight:600;font-size:0.85rem;border-bottom:1px solid #30363d;}"
            "tr:hover td{background:#161b22;}"
            "a{color:#58a6ff;text-decoration:none;}a:hover{text-decoration:underline;}"
            ".size{color:#8b949e;font-size:0.85rem;}"
            "</style></head><body>";
    html += "<h1>Index of " + displayPath.toHtmlEscaped() + "</h1>";
    html += "<table><tr><th>Name</th><th>Size</th><th>Last Modified</th></tr>";

    if (displayPath != "/") {
        html += "<tr><td><a href=\"../\">../</a></td><td class=\"size\">\u2014</td><td></td></tr>";
    }

    QFileInfoList entries = QDir(realDirPath).entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot, QDir::DirsFirst | QDir::Name);
    for (const QFileInfo &fi : entries) {
        QString name = fi.fileName() + (fi.isDir() ? "/" : "");
        QString href = QUrl::toPercentEncoding(fi.fileName()) + (fi.isDir() ? "/" : "");
        QString size = fi.isDir() ? QString("\u2014") : QString::number(fi.size()) + " B";
        html += "<tr><td><a href=\"" + href + "\">" + name.toHtmlEscaped() + "</a></td>"
                "<td class=\"size\">" + size + "</td>"
                "<td class=\"size\">" + fi.lastModified().toString("yyyy-MM-dd HH:mm") + "</td></tr>";
    }

    html += "</table></body></html>";
    return html.toUtf8();
}

HttpResponse StaticFileHandler::serve(const QString &rootDir, const QString &urlPath, bool includeBody,
                                       const QString &defaultDocument, bool autoIndex)
{
    QString safePath = resolveSafePath(rootDir, urlPath);
    if (safePath.isEmpty())
        return HttpResponse::error(403, "Access to the requested path is forbidden.");

    QFileInfo info(safePath);

    // Directory requests fall back to the configured default document.
    if (info.isDir()) {
        QFileInfo indexInfo(QDir(safePath).filePath(defaultDocument));
        if (indexInfo.exists() && indexInfo.isFile()) {
            info = indexInfo;
        } else if (autoIndex) {
            QByteArray listing = generateDirectoryListing(safePath, urlPath);
            return HttpResponse::ok(includeBody ? listing : QByteArray(), "text/html; charset=utf-8");
        } else {
            return notFoundResponse(rootDir, "The requested resource was not found on this server.");
        }
    }

    if (!info.exists() || !info.isFile())
        return notFoundResponse(rootDir, "The requested resource was not found on this server.");

    QFile file(info.absoluteFilePath());
    if (!file.open(QIODevice::ReadOnly))
        return HttpResponse::error(403, "The requested file could not be opened.");

    QByteArray content = includeBody ? file.readAll() : QByteArray();
    HttpResponse resp = HttpResponse::ok(content, mimeTypeForFile(info.absoluteFilePath()));

    if (!includeBody) {
        // HEAD: headers must still reflect the real file size.
        resp.headers.insert("Content-Length", QString::number(info.size()));
    }
    return resp;
}

HttpResponse StaticFileHandler::store(const QString &rootDir, const QString &urlPath, const QByteArray &content)
{
    QString safePath = resolveSafePath(rootDir, urlPath);
    if (safePath.isEmpty())
        return HttpResponse::error(403, "Access to the requested path is forbidden.");

    if (urlPath.isEmpty() || urlPath == "/")
        return HttpResponse::error(400, "A target file name is required for uploads.");

    QFileInfo info(safePath);
    QDir().mkpath(info.absolutePath()); // create intermediate directories as needed

    bool existedBefore = info.exists();

    QFile file(safePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return HttpResponse::error(500, "The server could not write the uploaded file.");

    file.write(content);
    file.close();

    return existedBefore ? HttpResponse::ok("File updated.\n") : HttpResponse::created("File created.\n");
}

HttpResponse StaticFileHandler::remove(const QString &rootDir, const QString &urlPath)
{
    QString safePath = resolveSafePath(rootDir, urlPath);
    if (safePath.isEmpty())
        return HttpResponse::error(403, "Access to the requested path is forbidden.");

    QFileInfo info(safePath);
    if (!info.exists() || !info.isFile())
        return HttpResponse::error(404, "The file to delete was not found.");

    if (!QFile::remove(safePath))
        return HttpResponse::error(500, "The server could not delete the file.");

    return HttpResponse::noContent();
}
