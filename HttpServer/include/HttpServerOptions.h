// HttpServerOptions.h
// Configurable "professional web server" settings: response banner,
// default document, directory listing, CORS, and upload size limit.
// Grouped into one struct so WebServerEngine's start()/startSecure() API
// doesn't grow a new parameter every time a setting is added.
#pragma once

#include <QString>

struct HttpServerOptions
{
    /// Value sent in the "Server:" response header and used for logging context.
    QString serverName = "CustomWebServer/1.0";

    /// File served for a directory request when present (e.g. "index.html").
    QString defaultDocument = "index.html";

    /// When true, a directory request with no default document present gets an
    /// auto-generated HTML directory listing instead of a 404.
    bool autoIndexEnabled = false;

    /// When true, every response includes permissive CORS headers
    /// (Access-Control-Allow-Origin: *), so browser-based clients on another
    /// origin can call this server's API/static routes directly.
    bool corsEnabled = false;

    /// Upper bound on PUT/upload request body size, in bytes. Requests over
    /// this limit are rejected with 413 Payload Too Large.
    qint64 maxUploadBytes = 50LL * 1024 * 1024; // 50 MB
};
