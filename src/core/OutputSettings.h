#pragma once

#include "Multiview.h"
#include "OutputSource.h"

#include <QString>
#include <QVariantMap>

#include <array>

namespace fourclip {

inline constexpr int ExternalOutputCount = 4;

// Para onde a saída vai.
struct OutputDestination
{
    enum class Kind {
        AutoScreen,    // tela cheia no segundo monitor, qual for (sem ele: janela)
        Screen,        // tela cheia num monitor escolhido (`screen` = ScreenInfo::id)
        Window,        // janela comum, para testar com um monitor só
        Ndi,           // NDI na rede (motor)
        Sdi,           // placa SDI/HDMI (motor)
        VirtualCamera, // câmera virtual para Zoom, Meet (motor)
    };

    Kind kind = Kind::AutoScreen;
    QString screen;

    bool operator==(const OutputDestination &) const = default;

    // Desenhada por uma janela do 4clip num monitor (as demais são produzidas pelo motor).
    bool usesWindow() const { return kind == Kind::AutoScreen || kind == Kind::Screen || kind == Kind::Window; }

    // "auto", "screen:<id>", "window", "ndi", "sdi", "vcam".
    QString key() const;
    static OutputDestination fromKey(const QString &key, bool *ok = nullptr);
};

struct ExternalOutput
{
    OutputSource source;
    OutputDestination destination;
    bool active = false;

    bool operator==(const ExternalOutput &) const = default;
};

using ExternalOutputs = std::array<ExternalOutput, ExternalOutputCount>;

// Saídas externas e multiview (Configurações › Saídas externas e multiview). Fica no preset:
// o telão e o multiview fazem parte de como o evento é montado.
struct OutputSettings
{
    ExternalOutputs outputs = defaultOutputs();
    MultiviewSettings multiview;

    bool operator==(const OutputSettings &) const = default;

    // Saída 1: program no segundo monitor; 2: multiview numa janela; 3: program em NDI;
    // 4: preview na câmera virtual. Todas desligadas.
    static ExternalOutputs defaultOutputs();

    // Chaves: outputs (lista de {source, destination, active}), multiview (MultiviewSettings).
    QVariantMap toMap() const;
    static OutputSettings fromMap(const QVariantMap &map);
};

} // namespace fourclip
