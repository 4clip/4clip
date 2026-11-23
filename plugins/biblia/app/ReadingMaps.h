#pragma once

#include "BibleReading.h"
#include "DisplayStyle.h"
#include "ReadingView.h"

#include <QVariantList>
#include <QVariantMap>

namespace take::biblia {

// O que o QML lê da leitura (ReadingHub::current e ReadingHub::inputView), em mapas simples.
// Só lê: nada muda.
namespace ReadingMaps {

// {reference, abbreviation, visible, screen, screens, available}; vazio sem passagem. `screen`
// começa em 1 (0 sem tela), nas telas do estilo `style`.
QVariantMap current(const ReadingView &view, const BibleReading &reading, const DisplayStyle &style);
// {style, reference, abbreviation, version, visible, available, screen, screens, verses}.
QVariantMap inputView(const ReadingView &view, const BibleReading &reading, const DisplayStyle &style);
// [{number, label, preview, blank, current}] da passagem atual.
QVariantList verses(const ReadingView &view, const BibleReading &reading);

} // namespace ReadingMaps

} // namespace take::biblia
