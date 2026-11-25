#include "MatchCommands.h"

#include "ClockText.h"
#include "PlacarActions.h"

#include <QCoreApplication>

#include <algorithm>
#include <optional>
#include <utility>

namespace fourclip::placar::MatchCommands {

namespace {

using Simple = std::function<Change(MatchEditor &)>;
using WithParams = std::function<Change(MatchEditor &, const QVariantMap &)>;

Simple points(Side side, int delta)
{
    return [side, delta](MatchEditor &editor) { return editor.addPoints(side, delta); };
}

// Número inteiro de um parâmetro (texto pela API; número nos testes e no QML).
std::optional<int> intParam(const QVariantMap &params, const QString &name)
{
    bool ok = false;
    const int value = params.value(name).toString().trimmed().toInt(&ok);
    return ok ? std::optional<int>(value) : std::nullopt;
}

Change setScore(MatchEditor &editor, const QVariantMap &params)
{
    const std::optional<Side> side = sideOf(params.value(Actions::TeamParam).toString().trimmed());
    const std::optional<int> value = intParam(params, Actions::ValueParam);
    if (!side || !value)
        return Change::None;
    return editor.setPoints(*side, *value);
}

Change setClock(MatchEditor &editor, const QVariantMap &params)
{
    const std::optional<qint64> ms = ClockText::parse(params.value(Actions::ValueParam).toString());
    return ms ? editor.setClock(*ms) : Change::None;
}

// `value` começa em 1 (o primeiro período da lista), como o operador conta.
Change setPeriod(MatchEditor &editor, const QVariantMap &params)
{
    const std::optional<int> number = intParam(params, Actions::ValueParam);
    return number ? editor.goToPeriod(*number - 1) : Change::None;
}

Change setAdded(MatchEditor &editor, const QVariantMap &params)
{
    const std::optional<int> minutes = intParam(params, Actions::ValueParam);
    return minutes ? editor.setAdded(*minutes) : Change::None;
}

Command simple(const QString &id, const char *label, const char *icon, Simple operation)
{
    return Command {id, label, icon, {}, std::move(operation), {}};
}

Command withParams(const QString &id, const char *label, const QStringList &parameters, WithParams operation)
{
    return Command {id, label, "next", parameters, {}, std::move(operation)};
}

// A tabela de dados das ações (passa das ~20 linhas por ser uma linha por ação).
QList<Command> table()
{
    const QStringList value {Actions::ValueParam};
    return {
        simple(Actions::HomePlus, QT_TRANSLATE_NOOP("Placar", "Casa +1"), "plus", points(Side::Home, +1)),
        simple(Actions::AwayPlus, QT_TRANSLATE_NOOP("Placar", "Visitante +1"), "plus", points(Side::Away, +1)),
        simple(Actions::HomeMinus, QT_TRANSLATE_NOOP("Placar", "Casa −1"), "minus", points(Side::Home, -1)),
        simple(Actions::AwayMinus, QT_TRANSLATE_NOOP("Placar", "Visitante −1"), "minus", points(Side::Away, -1)),
        simple(Actions::HomePlus2, QT_TRANSLATE_NOOP("Placar", "Casa +2"), "plus", points(Side::Home, +2)),
        simple(Actions::HomePlus3, QT_TRANSLATE_NOOP("Placar", "Casa +3"), "plus", points(Side::Home, +3)),
        simple(Actions::AwayPlus2, QT_TRANSLATE_NOOP("Placar", "Visitante +2"), "plus", points(Side::Away, +2)),
        simple(Actions::AwayPlus3, QT_TRANSLATE_NOOP("Placar", "Visitante +3"), "plus", points(Side::Away, +3)),
        simple(Actions::ClockToggle, QT_TRANSLATE_NOOP("Placar", "Relógio: iniciar / pausar"), "toggle",
               [](MatchEditor &editor) { return editor.toggleClock(); }),
        simple(Actions::ClockStart, QT_TRANSLATE_NOOP("Placar", "Relógio: iniciar"), "play",
               [](MatchEditor &editor) { return editor.startClock(); }),
        simple(Actions::ClockPause, QT_TRANSLATE_NOOP("Placar", "Relógio: pausar"), "stop",
               [](MatchEditor &editor) { return editor.pauseClock(); }),
        simple(Actions::NextPeriod, QT_TRANSLATE_NOOP("Placar", "Próximo período"), "next",
               [](MatchEditor &editor) { return editor.nextPeriod(); }),
        simple(Actions::PreviousPeriod, QT_TRANSLATE_NOOP("Placar", "Período anterior"), "previous",
               [](MatchEditor &editor) { return editor.previousPeriod(); }),
        simple(Actions::AddedPlus, QT_TRANSLATE_NOOP("Placar", "Acréscimos +1 min"), "plus",
               [](MatchEditor &editor) { return editor.addAdded(+1); }),
        simple(Actions::AddedMinus, QT_TRANSLATE_NOOP("Placar", "Acréscimos −1 min"), "minus",
               [](MatchEditor &editor) { return editor.addAdded(-1); }),
        simple(Actions::Undo, QT_TRANSLATE_NOOP("Placar", "Desfazer a última mudança"), "previous",
               [](MatchEditor &editor) { return editor.undo(); }),
        simple(Actions::Reset, QT_TRANSLATE_NOOP("Placar", "Zerar o jogo"), "stop",
               [](MatchEditor &editor) { return editor.reset(); }),
        withParams(Actions::SetScore, QT_TRANSLATE_NOOP("Placar", "Pontos do time"),
                   {Actions::TeamParam, Actions::ValueParam}, setScore),
        withParams(Actions::SetClock, QT_TRANSLATE_NOOP("Placar", "Acertar o relógio"), value, setClock),
        withParams(Actions::SetPeriod, QT_TRANSLATE_NOOP("Placar", "Ir para o período"), value, setPeriod),
        withParams(Actions::SetAdded, QT_TRANSLATE_NOOP("Placar", "Acréscimos em minutos"), value, setAdded),
    };
}

const Command *find(const QString &actionId)
{
    const QList<Command> &commands = all();
    const auto found = std::find_if(commands.cbegin(), commands.cend(),
                                    [&](const Command &command) { return command.id == actionId; });
    return found == commands.cend() ? nullptr : &*found;
}

} // namespace

const QList<Command> &all()
{
    static const QList<Command> commands = table();
    return commands;
}

bool needsParameters(const QString &actionId)
{
    const Command *command = find(actionId);
    return command && !command->parameters.isEmpty();
}

bool isSimple(const QString &actionId)
{
    const Command *command = find(actionId);
    return command && command->parameters.isEmpty();
}

Change run(MatchEditor &editor, const QString &actionId)
{
    const Command *command = find(actionId);
    return command && command->run ? command->run(editor) : Change::None;
}

Change runWith(MatchEditor &editor, const QString &actionId, const QVariantMap &params)
{
    const Command *command = find(actionId);
    if (command && command->runWith)
        return command->runWith(editor, params);
    return run(editor, actionId);
}

} // namespace fourclip::placar::MatchCommands
