// Router.cpp
#include "Router.h"

void Router::addRoute(const QString &method, const QString &path, Handler handler)
{
    m_routes.insert(qMakePair(method.toUpper(), path), std::move(handler));
}

void Router::setDefaultHandler(DefaultHandler handler)
{
    m_defaultHandler = std::move(handler);
}

void Router::setResponseDecorator(std::function<void(HttpResponse &)> decorator)
{
    m_responseDecorator = std::move(decorator);
}

void Router::decorate(HttpResponse &response) const
{
    if (m_responseDecorator)
        m_responseDecorator(response);
}

HttpResponse Router::dispatch(const HttpRequest &request) const
{
    HttpResponse response;

    auto key = qMakePair(request.method.toUpper(), request.path);
    auto it = m_routes.find(key);
    if (it != m_routes.end()) {
        response = it.value()(request);
    } else if (m_defaultHandler) {
        response = m_defaultHandler(request);
    } else {
        response = HttpResponse::error(404, "No handler is registered for this route.");
    }

    decorate(response);
    return response;
}