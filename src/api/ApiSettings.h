#pragma once

#include <QVariantMap>

namespace take {

// Configurações › API e WebSocket. Valem para o computador (QSettings do app), não para o
// preset: o Stream Deck e o app de celular apontam para esta máquina, qualquer que seja o evento.
struct ApiSettings
{
    static constexpr int DefaultWebSocketPort = 4600;
    static constexpr int DefaultHttpPort = 4601;
    // Abaixo de 1024 o sistema pede privilégio de administrador.
    static constexpr int MinPort = 1024;
    static constexpr int MaxPort = 65535;

    bool webSocketEnabled = false;
    int webSocketPort = DefaultWebSocketPort;
    bool httpEnabled = false;
    int httpPort = DefaultHttpPort;

    bool operator==(const ApiSettings &) const = default;

    static bool isValidPort(int port) { return port >= MinPort && port <= MaxPort; }

    // Chaves: webSocketEnabled, webSocketPort, httpEnabled, httpPort.
    // Porta fora da faixa volta ao padrão.
    QVariantMap toMap() const;
    static ApiSettings fromMap(const QVariantMap &map);
};

} // namespace take
