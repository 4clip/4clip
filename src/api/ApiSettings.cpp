#include "ApiSettings.h"

namespace take {

namespace {

const QString WebSocketEnabledKey = QStringLiteral("webSocketEnabled");
const QString WebSocketPortKey = QStringLiteral("webSocketPort");
const QString HttpEnabledKey = QStringLiteral("httpEnabled");
const QString HttpPortKey = QStringLiteral("httpPort");

int portOr(const QVariant &value, int fallback)
{
    bool ok = false;
    const int port = value.toInt(&ok);
    return ok && ApiSettings::isValidPort(port) ? port : fallback;
}

} // namespace

QVariantMap ApiSettings::toMap() const
{
    return {
        {WebSocketEnabledKey, webSocketEnabled},
        {WebSocketPortKey, webSocketPort},
        {HttpEnabledKey, httpEnabled},
        {HttpPortKey, httpPort},
    };
}

ApiSettings ApiSettings::fromMap(const QVariantMap &map)
{
    ApiSettings settings;
    settings.webSocketEnabled = map.value(WebSocketEnabledKey, false).toBool();
    settings.webSocketPort = portOr(map.value(WebSocketPortKey), DefaultWebSocketPort);
    settings.httpEnabled = map.value(HttpEnabledKey, false).toBool();
    settings.httpPort = portOr(map.value(HttpPortKey), DefaultHttpPort);
    return settings;
}

} // namespace take
