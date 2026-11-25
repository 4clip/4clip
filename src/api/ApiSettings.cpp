#include "ApiSettings.h"

#include <algorithm>

namespace fourclip {

namespace {

const QString WebSocketEnabledKey = QStringLiteral("webSocketEnabled");
const QString WebSocketPortKey = QStringLiteral("webSocketPort");
const QString HttpEnabledKey = QStringLiteral("httpEnabled");
const QString HttpPortKey = QStringLiteral("httpPort");
const QString ObsWebSocketEnabledKey = QStringLiteral("obsWebSocketEnabled");
const QString ObsWebSocketPortKey = QStringLiteral("obsWebSocketPort");

int portOr(const QVariant &value, int fallback)
{
    bool ok = false;
    const int port = value.toInt(&ok);
    return ok && ApiSettings::isValidPort(port) ? port : fallback;
}

} // namespace

std::array<int ApiSettings::*, 3> ApiSettings::ports()
{
    return {&ApiSettings::webSocketPort, &ApiSettings::httpPort, &ApiSettings::obsWebSocketPort};
}

bool ApiSettings::acceptsPort(int ApiSettings::*port, int value) const
{
    if (!isValidPort(value))
        return false;
    for (int ApiSettings::*other : ports()) {
        if (other != port && this->*other == value)
            return false;
    }
    return true;
}

QVariantMap ApiSettings::toMap() const
{
    return {
        {WebSocketEnabledKey, webSocketEnabled},
        {WebSocketPortKey, webSocketPort},
        {HttpEnabledKey, httpEnabled},
        {HttpPortKey, httpPort},
        {ObsWebSocketEnabledKey, obsWebSocketEnabled},
        {ObsWebSocketPortKey, obsWebSocketPort},
    };
}

ApiSettings ApiSettings::fromMap(const QVariantMap &map)
{
    ApiSettings settings;
    settings.webSocketEnabled = map.value(WebSocketEnabledKey, false).toBool();
    settings.webSocketPort = portOr(map.value(WebSocketPortKey), DefaultWebSocketPort);
    settings.httpEnabled = map.value(HttpEnabledKey, false).toBool();
    settings.httpPort = portOr(map.value(HttpPortKey), DefaultHttpPort);
    settings.obsWebSocketEnabled = map.value(ObsWebSocketEnabledKey, false).toBool();
    settings.obsWebSocketPort = portOr(map.value(ObsWebSocketPortKey), DefaultObsWebSocketPort);
    settings.separatePorts();
    return settings;
}

// Gravado antes de existir o obs-websocket, o WebSocket ou o HTTP pode estar na 4455, que é o
// padrão dele. Quem vem antes em ports() fica com a porta; o outro sobe até a próxima livre.
void ApiSettings::separatePorts()
{
    const auto all = ports();
    for (auto port = all.begin(); port != all.end(); ++port) {
        const auto usedBefore = [&](int value) {
            return std::any_of(all.begin(), port, [&](int ApiSettings::*earlier) { return this->*earlier == value; });
        };
        while (usedBefore(this->**port))
            this->**port = this->**port < MaxPort ? this->**port + 1 : MinPort;
    }
}

} // namespace fourclip
