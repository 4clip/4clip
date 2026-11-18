#include "ApiTransport.h"

namespace take::meuhinario {

QString routeOf(const ApiRequest &request)
{
    switch (request.method) {
    case HttpMethod::Get: return QStringLiteral("GET ") + request.path;
    case HttpMethod::Post: return QStringLiteral("POST ") + request.path;
    case HttpMethod::Delete: return QStringLiteral("DELETE ") + request.path;
    }
    return request.path;
}

} // namespace take::meuhinario
