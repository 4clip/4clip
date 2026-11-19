#pragma once

#include <QString>

// Ids das ações do plugin (contrato público: vão em atalhos e gatilhos dos presets).
namespace take::meuhinario::Actions {

inline const QString Next = QStringLiteral("meuhinario.next");
inline const QString Previous = QStringLiteral("meuhinario.previous");
inline const QString Present = QStringLiteral("meuhinario.present");
inline const QString Stop = QStringLiteral("meuhinario.stop");
inline const QString Toggle = QStringLiteral("meuhinario.toggle");
inline const QString NextHymn = QStringLiteral("meuhinario.nextHymn");
inline const QString PreviousHymn = QStringLiteral("meuhinario.previousHymn");
inline const QString First = QStringLiteral("meuhinario.first");
inline const QString OpenWindow = QStringLiteral("meuhinario.openWindow");

// Com parâmetros (só pela API do Take; atalhos e gatilhos não mandam parâmetros):
// estrofe `value` (1 = primeira; "chorus" = o refrão) do hino no ar.
inline const QString Stanza = QStringLiteral("meuhinario.stanza");
// Hino `number` (do hinário `hymnal`, opcional) na apresentação principal, como na janela Hinário.
inline const QString Open = QStringLiteral("meuhinario.open");
// Hino `number` (e `hymnal`) no fim da fila da apresentação principal.
inline const QString QueueAdd = QStringLiteral("meuhinario.queueAdd");

// Nomes dos parâmetros.
inline const QString ValueParam = QStringLiteral("value");
inline const QString NumberParam = QStringLiteral("number");
inline const QString HymnalParam = QStringLiteral("hymnal");
inline const QString ChorusValue = QStringLiteral("chorus");

} // namespace take::meuhinario::Actions
