// Router.h
// Maps (method, exact path) pairs to handler functions (Strategy pattern).
// Falls back to a "default handler" (static files / upload / delete) when
// no exact route matches, so the server behaves like a REST-capable static
// file server without hard-coding every path.
#pragma once

#include "HttpRequest.h"
#include "HttpResponse.h"
#include <functional>
#include <QMap>
#include <QPair>
#include <QString>

class Router
{
public:
    using Handler = std::function<HttpResponse(const HttpRequest &)>;
    using DefaultHandler = std::function<HttpResponse(const HttpRequest &)>;

    /// Register an exact-match route, e.g. addRoute("GET", "/api/status", handler).
    void addRoute(const QString &method, const QString &path, Handler handler);

    /// Handler used when no exact route matches (typically static file serving).
    void setDefaultHandler(DefaultHandler handler);

    /// Optional post-processing hook applied to every response before it's
    /// sent (used for cross-cutting concerns like a custom Server header or
    /// CORS headers, so they don't need to be threaded through every handler).
    void setResponseDecorator(std::function<void(HttpResponse &)> decorator);

    /// Applies the response decorator (custom Server header, CORS, etc.) to
    /// any response - including ones HttpConnection builds itself for
    /// connection-level errors that never reach dispatch() (e.g. 413/431).
    void decorate(HttpResponse &response) const;

    /// Dispatches the request: exact route first, then the default handler.
    /// The returned response has already been decorated.
    HttpResponse dispatch(const HttpRequest &request) const;

private:
    QMap<QPair<QString, QString>, Handler> m_routes;
    DefaultHandler m_defaultHandler;
    std::function<void(HttpResponse &)> m_responseDecorator;
};
