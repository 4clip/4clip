#pragma once

#include "ProjectTemplates.h"

namespace take {

// Modelo "Evento esportivo": três câmeras, placar, replay ligado e 1080p60. O placar sai como
// título (o substituto) e vira o input do plugin Placar quando ele está ativo (pluginSlots).
namespace SportsTemplate {

ProjectTemplate info();
Project create();
QList<TemplatePluginSlot> pluginSlots();

} // namespace SportsTemplate
} // namespace take
