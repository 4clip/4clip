#pragma once

#include "BibleReading.h"
#include "DisplayStyle.h"
#include "ReadingView.h"

#include <QVariantMap>

namespace fourclip::biblia {

// O que o QML lê da leitura (ReadingHub::current e ReadingHub::inputView), em mapas simples.
// Só lê: nada muda.
namespace ReadingMaps {

// {reference, abbreviation, visible, screen, screens, available}; vazio sem passagem. `screen`
// começa em 1 (0 sem tela), nas telas do estilo `style`.
QVariantMap current(const ReadingView &view, const BibleReading &reading, const DisplayStyle &style);
// {style, reference, abbreviation, version, visible, available, screen, screens}. Os versículos
// da passagem ficam no ReadingHub::verses (modelo, sem refazer a lista a cada tela).
QVariantMap inputView(const ReadingView &view, const BibleReading &reading, const DisplayStyle &style);

} // namespace ReadingMaps

} // namespace fourclip::biblia
