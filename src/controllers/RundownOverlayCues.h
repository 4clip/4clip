#pragma once

#include "Rundown.h"

#include <QPointer>

namespace fourclip {

class OverlayController;

// Overlays dos itens da Programação (o nome do pregador sobre a câmera): quando um item vai ao
// ar, liga os overlays dele nos canais; quando sai, desliga os que ele ligou e que continuam no
// canal, menos os que o item seguinte também quer no mesmo canal (sem piscar). Canais que o
// item não usa ficam como o operador deixou.
// `follow` é para o ar de verdade; `adopt` (edição, preset aberto) só lembra o item no ar e os
// overlays dele, sem ligar nada: editar o item nunca mexe no ar.
class RundownOverlayCues
{
public:
    explicit RundownOverlayCues(OverlayController *overlays);

    // O item no ar agora (nullptr: nenhum item da programação no ar).
    void follow(const RundownItem *item);
    void adopt(const RundownItem *item);

private:
    void leave(const RundownOverlays &next);
    void enter(const RundownOverlays &overlays);

    QPointer<OverlayController> m_overlays;
    RundownItemId m_item = NoRundownItem;
    RundownOverlays m_applied = NoRundownOverlays;
};

} // namespace fourclip
