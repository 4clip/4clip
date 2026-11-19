#pragma once

#include <QSize>
#include <QString>
#include <QVariantMap>

#include <array>

namespace take {

// Configuração de um input Navegador (página da web ou overlay HTML), guardada em
// Input::settings: "url", "width", "height", "fps", "zoom" (%), "transparent", "css",
// "pageAudio", "reloadOnAir" e "stopOffAir". Também descreve a página de um input de plugin
// (WebPage do PluginHost), que passa pelo mesmo caminho no motor.
struct BrowserSource
{
    static constexpr QSize DefaultSize{1920, 1080};
    static constexpr int MinSide = 16;
    static constexpr int MaxSide = 3840; // 4K, também na vertical
    static constexpr int DefaultFps = 30;
    static constexpr std::array<int, 3> FpsChoices{30, 60, 15};
    static constexpr int DefaultZoomPercent = 100;
    static constexpr std::array<int, 4> ZoomChoicesPercent{100, 125, 150, 200};

    QString url;
    QSize size = DefaultSize;
    int fps = DefaultFps;
    int zoomPercent = DefaultZoomPercent;
    bool transparent = true; // overlays: só o conteúdo, sem o fundo branco
    QString css;             // CSS extra do operador, por cima da página
    bool pageAudio = false;  // som da página no program (desligado evita surpresas)
    bool reloadOnAir = false; // recarrega ao entrar no ar (reinicia contadores e animações)
    bool stopOffAir = false;  // "Pausar fora do ar": a página fecha fora do preview e do program

    // Lido do preset: tamanho, quadros e zoom fora dos limites (preset editado à mão) voltam ao
    // padrão ou aos limites, em vez de chegarem ao motor.
    static BrowserSource fromSettings(const QVariantMap &settings);
    QVariantMap toSettings() const;
    // Sem endereço: um input de plugin sem página volta ao quadro desenhado por ele.
    bool isEmpty() const { return url.trimmed().isEmpty(); }

    bool operator==(const BrowserSource &) const = default;
};

} // namespace take
