#pragma once

#include <QString>

// Ids das ações do plugin Bíblia (contrato público: vão em atalhos, gatilhos e na API do 4clip).
namespace fourclip::biblia::Actions {

// Andam uma tela (um versículo, ou a parte seguinte de um versículo dividido); param no fim.
inline const QString Next = QStringLiteral("biblia.next");
inline const QString Previous = QStringLiteral("biblia.previous");
inline const QString Toggle = QStringLiteral("biblia.toggle");
inline const QString Present = QStringLiteral("biblia.present");
inline const QString Stop = QStringLiteral("biblia.stop");
inline const QString First = QStringLiteral("biblia.first");
// Próxima e anterior da fila "LEITURAS DE HOJE".
inline const QString NextPassage = QStringLiteral("biblia.nextPassage");
inline const QString PreviousPassage = QStringLiteral("biblia.previousPassage");
// Só na frente do computador (não vai para a API).
inline const QString OpenWindow = QStringLiteral("biblia.openWindow");

// Com parâmetros (só pela API do 4clip; atalhos e gatilhos não mandam parâmetros):
// abre e mostra a passagem `reference` ("Sl 23.1-3") na versão `version` (id ou sigla; opcional).
inline const QString Open = QStringLiteral("biblia.open");
// Põe a passagem `reference` (e `version`) no fim da fila.
inline const QString QueueAdd = QStringLiteral("biblia.queueAdd");
// Tira da fila a passagem na posição `index` (0 = a primeira; a atual não sai).
inline const QString QueueRemove = QStringLiteral("biblia.queueRemove");
// Leva a passagem da posição `from` para a `to` (0 = a primeira).
inline const QString QueueMove = QStringLiteral("biblia.queueMove");
// Vai para o versículo `value` (número do versículo, dentro da passagem atual) e mostra.
inline const QString Verse = QStringLiteral("biblia.verse");

// Nomes dos parâmetros.
inline const QString ReferenceParam = QStringLiteral("reference");
inline const QString VersionParam = QStringLiteral("version");
inline const QString IndexParam = QStringLiteral("index");
inline const QString FromParam = QStringLiteral("from");
inline const QString ToParam = QStringLiteral("to");
inline const QString ValueParam = QStringLiteral("value");

} // namespace fourclip::biblia::Actions
