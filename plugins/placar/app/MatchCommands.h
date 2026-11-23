#pragma once

#include "MatchEditor.h"

#include <QString>
#include <QVariantMap>

namespace take::placar {

// Id de ação (PlacarActions.h) → operação do jogo. As ações sem parâmetro (atalhos, gatilhos,
// cartão, API) ficam numa tabela; as com parâmetro (só API) leem `team` e `value`, sempre texto.
// Ação desconhecida, parâmetro inválido ou operação que não muda nada: Change::None.
namespace MatchCommands {

// A ação pede parâmetros (setScore, setClock, setPeriod, setAdded).
bool needsParameters(const QString &actionId);
// Ação sem parâmetros conhecida (as da tabela).
bool isSimple(const QString &actionId);
Change run(MatchEditor &editor, const QString &actionId);
Change runWith(MatchEditor &editor, const QString &actionId, const QVariantMap &params);

} // namespace MatchCommands

} // namespace take::placar
