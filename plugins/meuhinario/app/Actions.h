#pragma once

#include <QString>

// Ids das ações do plugin (contrato público: vão em atalhos e gatilhos dos presets).
namespace fourclip::meuhinario::Actions {

inline const QString Next = QStringLiteral("meuhinario.next");
inline const QString Previous = QStringLiteral("meuhinario.previous");
inline const QString Present = QStringLiteral("meuhinario.present");
inline const QString Stop = QStringLiteral("meuhinario.stop");
inline const QString Toggle = QStringLiteral("meuhinario.toggle");
inline const QString NextHymn = QStringLiteral("meuhinario.nextHymn");
inline const QString PreviousHymn = QStringLiteral("meuhinario.previousHymn");
inline const QString First = QStringLiteral("meuhinario.first");
inline const QString OpenWindow = QStringLiteral("meuhinario.openWindow");

// Com parâmetros (só pela API do 4clip; atalhos e gatilhos não mandam parâmetros):
// estrofe `value` (1 = primeira; "chorus" = o refrão) do hino no ar.
inline const QString Stanza = QStringLiteral("meuhinario.stanza");
// Hino `number` (do hinário `hymnal`, opcional) na apresentação principal, como na janela Hinário.
inline const QString Open = QStringLiteral("meuhinario.open");
// Hino `number` (e `hymnal`) no fim da fila da apresentação principal.
inline const QString QueueAdd = QStringLiteral("meuhinario.queueAdd");

// Tira da fila o hino na posição `index` (0 = o primeiro; o hino atual não sai).
inline const QString QueueRemove = QStringLiteral("meuhinario.queueRemove");
// Leva o hino da posição `from` para a `to` da fila (0 = o primeiro).
inline const QString QueueMove = QStringLiteral("meuhinario.queueMove");

// Consulta (FourclipPlugin::query, só pela API): hinos do cache deste computador cujo título ou
// número tem o texto `query`, no hinário `hymnal` (opcional), até `limit`. Ver HymnTitleSearch.
inline const QString Search = QStringLiteral("meuhinario.search");

// Programação do 4clip (HymnRundownCues): abre o hino `hymn` (id) na apresentação do input ao
// levar o item ao ar. Só a Programação a usa; não vai para a API (remote = false).
inline const QString Cue = QStringLiteral("meuhinario.cue");
// Consulta (FourclipPlugin::query, InputType::rundownCuesQuery): os hinos da fila da apresentação
// do input `input` como itens da Programação.
inline const QString RundownCuesQuery = QStringLiteral("meuhinario.rundownCues");

// Nomes dos parâmetros.
inline const QString ValueParam = QStringLiteral("value");
inline const QString NumberParam = QStringLiteral("number");
inline const QString HymnalParam = QStringLiteral("hymnal");
inline const QString IndexParam = QStringLiteral("index");
inline const QString FromParam = QStringLiteral("from");
inline const QString ToParam = QStringLiteral("to");
inline const QString QueryParam = QStringLiteral("query");
inline const QString LimitParam = QStringLiteral("limit");
inline const QString HymnParam = QStringLiteral("hymn");
inline const QString InputParam = QStringLiteral("input");
inline const QString ChorusValue = QStringLiteral("chorus");

} // namespace fourclip::meuhinario::Actions
