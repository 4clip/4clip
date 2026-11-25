#include "ApiTransport.h"

namespace fourclip::plugincommon {

QByteArray ApiResponse::header(const QByteArray &name) const
{
    for (const auto &[key, value] : headers) {
        if (key.compare(name, Qt::CaseInsensitive) == 0)
            return value;
    }
    return {};
}

QString routeOf(const ApiRequest &request)
{
    switch (request.method) {
    case HttpMethod::Get: return QStringLiteral("GET ") + request.path;
    case HttpMethod::Post: return QStringLiteral("POST ") + request.path;
    case HttpMethod::Delete: return QStringLiteral("DELETE ") + request.path;
    }
    return request.path;
}

} // namespace fourclip::plugincommon
