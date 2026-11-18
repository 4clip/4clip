#pragma once

#include "InputId.h"

#include <QList>
#include <QVariantList>

namespace take {

// Ação automática quando o input entra ou sai do program (aba Gatilhos).
struct Trigger
{
    enum class When {
        OnAir,  // entrou no program
        OffAir, // saiu do program
    };

    enum class Action {
        OverlayIn,      // liga `input` no overlay `channel`
        OverlayOut,     // desliga o overlay `channel`
        StartRecording,
        StopRecording,
        PluginAction, // ação de plugin `pluginAction` no `input` (NoInput: o input do plugin no ar)
    };

    When when = When::OnAir;
    Action action = Action::OverlayIn;
    int channel = 0;          // 0 a OverlayChannelCount-1, para as ações de overlay
    InputId input = NoInput;  // para OverlayIn e PluginAction
    QString pluginAction;     // para PluginAction ("meuhinario.present")

    bool operator==(const Trigger &) const = default;

    // Lista de {when: "onAir"|"offAir", action: "overlayIn"|"overlayOut"|"startRecording"|
    // "stopRecording"|"pluginAction", channel, input, pluginAction}. Itens com nomes desconhecidos são ignorados.
    static QVariantList toList(const QList<Trigger> &triggers);
    static QList<Trigger> fromList(const QVariantList &list);
};

} // namespace take
