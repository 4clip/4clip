#pragma once

#include "InputId.h"
#include "KnownHymns.h"
#include "Presentation.h"

#include <QVariantMap>

namespace fourclip::meuhinario {

// O estado público do hinário no "state" da API do 4clip (PluginHost::publishState, chave
// "hymnal"): o hino da apresentação principal, a estrofe, a letra oculta ou não e a fila.
// Mesmos campos do hymn.changed, mais `input` (um input Hinário da apresentação: as funções
// Hymn* da API sem input agem nele), `hidden`, `end` e `queue`; sem hino, hymnal/number/title
// vêm nulos. Formato exato em docs/API.md.
namespace HymnalState {

inline const QString Key = QStringLiteral("hymnal");

struct Source
{
    QString presentation;
    InputId input = NoInput;
    const Presentation *show = nullptr;
};

QVariantMap of(const Source &source, KnownHymns &known);

} // namespace HymnalState
} // namespace fourclip::meuhinario
