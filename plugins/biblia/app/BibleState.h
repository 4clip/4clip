#pragma once

#include "BibleReading.h"
#include "BibleSlides.h"
#include "InputId.h"
#include "PassageText.h"

#include <QList>
#include <QVariantMap>

namespace fourclip::biblia {

// O estado público da Bíblia no "state" da API do 4clip (PluginHost::publishState, chave
// "bible"): {input, version, versionName, reference, book, chapter, start, end, verse, visible,
// screen, screens, queue: [{reference, current}]}. `input` é o primeiro input Bíblia da grade
// (as ações sem input agem no Bíblia no ar, senão nele); `screen` começa em 1 e vale 0 sem tela;
// sem passagem, os campos dela vêm nulos. Sem input Bíblia o mapa fica vazio (tira a chave).
// Formato exato em docs/API.md.
namespace BibleState {

inline const QString Key = QStringLiteral("bible");

struct Source
{
    InputId input = NoInput;
    const BibleReading *reading = nullptr;
    QList<BibleScreen> screens; // as telas do `input`, no estilo dele
};

QVariantMap of(const Source &source, const PassageText &text);

} // namespace BibleState
} // namespace fourclip::biblia
