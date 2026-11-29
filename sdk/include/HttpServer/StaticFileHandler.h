// StaticFileHandler.h
// Serves static files from a configured root directory.
// Guards against path traversal (e.g. "/../../etc/passwd").
#pragma once

#include "HttpRequest.h"
#include "HttpResponse.h"
#include <QString>

class StaticFileHandler
{
public:
    /// Serve a GET/HEAD request for urlPath rooted at rootDir.
    /// includeBody=false is used for HEAD requests (headers only).
    /// defaultDocument is served for directory requests when present (e.g. "index.html").
    /// If it's missing and autoIndex is true, an HTML directory listing is generated instead of a 404.
    static HttpResponse serve(const QString &rootDir, const QString &urlPath, bool includeBody = true,
                               const QString &defaultDocument = "index.html", bool autoIndex = false);

    /// Write the request body to a file at urlPath under rootDir (used by PUT "upload").
    static HttpResponse store(const QString &rootDir, const QString &urlPath, const QByteArray &content);

    /// Remove the file at urlPath under rootDir (used by DELETE).
    static HttpResponse remove(const QString &rootDir, const QString &urlPath);

    /// Resolves urlPath against rootDir, returning an empty string if the
    /// resolved path would escape rootDir (path traversal attempt).
    static QString resolveSafePath(const QString &rootDir, const QString &urlPath);

    /// Best-effort MIME type lookup based on file extension.
    static QString mimeTypeForFile(const QString &filePath);

    /// Builds a 404 response, serving "<rootDir>/404.html" instead of the
    /// built-in error page when that file exists (a "custom error page").
    static HttpResponse notFoundResponse(const QString &rootDir, const QString &message);

    /// Generates a simple HTML directory listing for a real, already-validated directory path.
    static QByteArray generateDirectoryListing(const QString &realDirPath, const QString &urlPath);
};
