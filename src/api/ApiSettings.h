#pragma once

#include <QVariantMap>

#include <array>

namespace fourclip {

// Configurações › API e WebSocket. Valem para o computador (QSettings do app), não para o
// preset: o Stream Deck e o app de celular apontam para esta máquina, qualquer que seja o evento.
struct ApiSettings
{
    static constexpr int DefaultWebSocketPort = 4600;
    static constexpr int DefaultHttpPort = 4601;
    // A porta que os apps do OBS já trazem configurada.
    static constexpr int DefaultObsWebSocketPort = 4455;
    // Abaixo de 1024 o sistema pede privilégio de administrador.
    static constexpr int MinPort = 1024;
    static constexpr int MaxPort = 65535;

    bool webSocketEnabled = false;
    int webSocketPort = DefaultWebSocketPort;
    bool httpEnabled = false;
    int httpPort = DefaultHttpPort;
    bool obsWebSocketEnabled = false;
    int obsWebSocketPort = DefaultObsWebSocketPort;

    bool operator==(const ApiSettings &) const = default;

    // As portas dos três servidores, para conferir que nenhum usa a de outro.
    static std::array<int ApiSettings::*, 3> ports();

    static bool isValidPort(int port) { return port >= MinPort && port <= MaxPort; }
    // Válida e livre: dois servidores na mesma porta, o segundo nunca abriria, e por causa do
    // próprio 4clip.
    bool acceptsPort(int ApiSettings::*port, int value) const;

    // Chaves: webSocketEnabled, webSocketPort, httpEnabled, httpPort, obsWebSocketEnabled,
    // obsWebSocketPort. Porta fora da faixa volta ao padrão; porta repetida vai para a próxima
    // livre (separatePorts).
    QVariantMap toMap() const;
    static ApiSettings fromMap(const QVariantMap &map);

private:
    void separatePorts();
};

} // namespace fourclip
