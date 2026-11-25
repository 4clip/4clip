#pragma once

#include "ProjectTemplates.h"

namespace fourclip {

// Modelo "Culto": câmeras do púlpito, geral e louvor, títulos, letras, versículo, avisos e roteiro
// do evento. As letras e o versículo saem como lower thirds (os substitutos) e viram os inputs do
// Meu Hinário e da Bíblia quando esses plugins estão ativos (pluginSlots).
namespace ChurchTemplate {

ProjectTemplate info();
Project create();
QList<TemplatePluginSlot> pluginSlots();

} // namespace ChurchTemplate
} // namespace fourclip
