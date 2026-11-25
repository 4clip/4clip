#pragma once

#include <QSize>
#include <QString>
#include <QVariantMap>

#include <array>

namespace fourclip {

// Configuração de um input Navegador (página da web ou overlay HTML), guardada em
// Input::settings: "url", "width", "height", "fps", "zoom" (%), "transparent", "css",
// "pageAudio", "reloadOnAir", "stopOffAir" e "interact". Também descreve a página de um input
// de plugin (WebPage do PluginHost), que passa pelo mesmo caminho no motor.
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
    // "Permitir interação": o operador clica, rola e digita na página pelo 4clip. Não muda a fonte
    // do motor (ver engineSettings), só se o 4clip repassa mouse e teclado.
    bool interact = false;

    // Lido do preset: tamanho, quadros e zoom fora dos limites (preset editado à mão) voltam ao
    // padrão ou aos limites, em vez de chegarem ao motor.
    static BrowserSource fromSettings(const QVariantMap &settings);
    QVariantMap toSettings() const;
    // As configurações de um input que a fonte do motor usa: sem "interact", que só decide se o
    // 4clip repassa mouse e teclado. Ligar ou desligar a interação não recria a página no ar.
    static QVariantMap engineSettings(QVariantMap settings);
    // Sem endereço: um input de plugin sem página volta ao quadro desenhado por ele.
    bool isEmpty() const { return url.trimmed().isEmpty(); }

    bool operator==(const BrowserSource &) const = default;
};

} // namespace fourclip
