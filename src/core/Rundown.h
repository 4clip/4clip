#pragma once

#include "InputId.h"

#include <QList>
#include <QString>
#include <QVariantMap>

#include <array>
#include <utility>

namespace fourclip {

// Ids de item e de bloco da programação: estáveis enquanto o preset existe (nunca a posição).
using RundownItemId = int;
using RundownBlockId = int;
constexpr RundownItemId NoRundownItem = 0;
constexpr RundownBlockId NoBlock = 0;
// Bloco ou item sem hora marcada.
constexpr int NoFixedMinute = -1;
// Canais de overlay que um item pode ligar (os mesmos OV1–4 do switcher; Project.h confere).
constexpr int RundownOverlayChannels = 4;
// Input de cada canal que o item liga ao ir ao ar; NoInput: o item não mexe no canal.
using RundownOverlays = std::array<InputId, RundownOverlayChannels>;
constexpr RundownOverlays NoRundownOverlays{NoInput, NoInput, NoInput, NoInput};

// Pedido ao plugin dono do input antes de o item ir ao ar (ex.: abrir o hino 15 no input
// Hinário). Vazio (sem ação) na maioria dos itens.
struct RundownCue
{
    QString action;     // ação com parâmetros do plugin dono do input ("meuhinario.cue")
    QVariantMap params; // {"hymn": 123}
    QString key;        // id da oferta do plugin ("hymn:123"), para achar a oferta de novo
    QString label;      // "Hino 15 · Castelo forte": o que o cartão mostra (fica no preset)

    bool isEmpty() const { return action.isEmpty(); }
    bool operator==(const RundownCue &) const = default;
};

// Um passo do roteiro: um input com a duração prevista e, às vezes, um pedido ao plugin. Itens do mesmo bloco ficam sempre
// seguidos na lista (RundownEditor garante).
// Opcionais do item:
//  - hora marcada: na hora, o item vai ao ar sozinho (RundownSchedule);
//  - tempo no ar: quando acaba, o próximo item da programação vai ao ar (RundownAirTimer);
//    0 = fica no ar até o operador trocar;
//  - overlays: ligados nos canais quando o item vai ao ar e desligados quando ele sai
//    (RundownOverlayCues). Editar o item nunca mexe no ar.
struct RundownItem
{
    RundownItemId id = NoRundownItem;
    InputId input = NoInput;
    int plannedMs = 0; // usada quando o input não tem mídia com duração conhecida
    RundownBlockId block = NoBlock;
    RundownCue cue;
    int fixedMinute = NoFixedMinute; // minutos desde a meia-noite
    int airLimitMs = 0;
    RundownOverlays overlays = NoRundownOverlays;

    bool hasOverlays() const;

    bool operator==(const RundownItem &) const = default;
};

// Bloco: itens seguidos com nome. "Avançar sozinho": quando a mídia de um item termina, o
// próximo item do bloco vai ao ar. Hora marcada: o bloco começa nessa hora no roteiro e, ao
// chegar a hora, o primeiro item vai ao ar sozinho (RundownSchedule). Hora de fim: o que vem
// depois do bloco começa nessa hora e, ao chegar a hora com o bloco no ar, vai ao ar sozinho.
struct RundownBlock
{
    RundownBlockId id = NoBlock;
    QString name;
    bool autoAdvance = false;
    int fixedMinute = NoFixedMinute; // minutos desde a meia-noite
    int endMinute = NoFixedMinute;

    bool operator==(const RundownBlock &) const = default;
};

// Programação (roteiro do evento): a sequência planejada de inputs, em blocos com horário.
// Fica no preset. As regras de edição estão em RundownEditor.
struct Rundown
{
    static constexpr int MinutesPerDay = 24 * 60;
    static constexpr int DefaultStartMinute = 19 * 60;
    static constexpr int DefaultPlannedMs = 5 * 60 * 1000;
    static constexpr int MaxDurationMs = 24 * 60 * 60 * 1000;

    static bool validMinute(int minute) { return minute == NoFixedMinute || (minute >= 0 && minute < MinutesPerDay); }

    int startMinute = DefaultStartMinute; // minutos desde a meia-noite
    QList<RundownItem> items;
    QList<RundownBlock> blocks;

    bool operator==(const Rundown &) const = default;

    int indexOf(RundownItemId id) const;
    const RundownItem *item(RundownItemId id) const;
    const RundownBlock *block(RundownBlockId id) const;
    RundownBlock *block(RundownBlockId id);
    // Bloco do item na posição `index`; NoBlock fora da lista.
    RundownBlockId blockAt(int index) const;
    // Posições do primeiro e do último item do bloco; {-1, -1} se não há itens.
    std::pair<int, int> blockRange(RundownBlockId id) const;
    RundownItemId nextItemId() const;
    RundownBlockId nextBlockId() const;

    QVariantMap toMap() const;
    static Rundown fromMap(const QVariantMap &map);
};

} // namespace fourclip
