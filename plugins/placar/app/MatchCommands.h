#pragma once

#include "MatchEditor.h"

#include <QList>
#include <QString>
#include <QStringList>
#include <QVariantMap>

#include <functional>

namespace fourclip::placar {

// Id de ação (PlacarActions.h) → operação do jogo, numa tabela só: o PlacarPlugin a percorre
// para registrar as ações (rótulo, ícone, parâmetros) e o hub a usa para despachar. As ações sem
// parâmetro (atalhos, gatilhos, cartão, API) têm `run`; as com parâmetro (só API) têm `runWith`,
// que lê `team` e `value`, sempre texto. Acrescentar uma ação é uma linha na tabela.
// Ação desconhecida, parâmetro inválido ou operação que não muda nada: Change::None.
namespace MatchCommands {

struct Command
{
    QString id;
    const char *label = nullptr; // QT_TRANSLATE_NOOP("Placar", …): quem registra traduz
    const char *icon = nullptr;
    QStringList parameters;      // vazio: ação sem parâmetro
    std::function<Change(MatchEditor &)> run;
    std::function<Change(MatchEditor &, const QVariantMap &)> runWith;
};

const QList<Command> &all();
// A ação pede parâmetros (setScore, setClock, setPeriod, setAdded).
bool needsParameters(const QString &actionId);
// Ação sem parâmetros conhecida.
bool isSimple(const QString &actionId);
Change run(MatchEditor &editor, const QString &actionId);
// Parâmetros a mais numa ação que não os usa são ignorados.
Change runWith(MatchEditor &editor, const QString &actionId, const QVariantMap &params);

} // namespace MatchCommands

} // namespace fourclip::placar
