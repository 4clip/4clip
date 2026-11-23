#include "MatchCommands.h"

#include "ClockText.h"
#include "PlacarActions.h"

#include <QHash>

#include <functional>
#include <optional>

namespace take::placar::MatchCommands {

namespace {

using Command = std::function<Change(MatchEditor &)>;

Command points(Side side, int delta)
{
    return [side, delta](MatchEditor &editor) { return editor.addPoints(side, delta); };
}

// Tabela das ações sem parâmetro: acrescentar uma é uma linha aqui e o rótulo no plugin.
const QHash<QString, Command> &simpleCommands()
{
    static const QHash<QString, Command> commands {
        {Actions::HomePlus, points(Side::Home, +1)},
        {Actions::AwayPlus, points(Side::Away, +1)},
        {Actions::HomeMinus, points(Side::Home, -1)},
        {Actions::AwayMinus, points(Side::Away, -1)},
        {Actions::HomePlus2, points(Side::Home, +2)},
        {Actions::HomePlus3, points(Side::Home, +3)},
        {Actions::AwayPlus2, points(Side::Away, +2)},
        {Actions::AwayPlus3, points(Side::Away, +3)},
        {Actions::ClockToggle, [](MatchEditor &editor) { return editor.toggleClock(); }},
        {Actions::ClockStart, [](MatchEditor &editor) { return editor.startClock(); }},
        {Actions::ClockPause, [](MatchEditor &editor) { return editor.pauseClock(); }},
        {Actions::NextPeriod, [](MatchEditor &editor) { return editor.nextPeriod(); }},
        {Actions::PreviousPeriod, [](MatchEditor &editor) { return editor.previousPeriod(); }},
        {Actions::AddedPlus, [](MatchEditor &editor) { return editor.addAdded(+1); }},
        {Actions::AddedMinus, [](MatchEditor &editor) { return editor.addAdded(-1); }},
        {Actions::Undo, [](MatchEditor &editor) { return editor.undo(); }},
        {Actions::Reset, [](MatchEditor &editor) { return editor.reset(); }},
    };
    return commands;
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

} // namespace

bool needsParameters(const QString &actionId)
{
    return actionId == Actions::SetScore || actionId == Actions::SetClock || actionId == Actions::SetPeriod
        || actionId == Actions::SetAdded;
}

bool isSimple(const QString &actionId)
{
    return simpleCommands().contains(actionId);
}

Change run(MatchEditor &editor, const QString &actionId)
{
    const auto command = simpleCommands().constFind(actionId);
    return command == simpleCommands().cend() ? Change::None : (*command)(editor);
}

Change runWith(MatchEditor &editor, const QString &actionId, const QVariantMap &params)
{
    if (actionId == Actions::SetScore)
        return setScore(editor, params);
    if (actionId == Actions::SetClock)
        return setClock(editor, params);
    if (actionId == Actions::SetPeriod)
        return setPeriod(editor, params);
    if (actionId == Actions::SetAdded)
        return setAdded(editor, params);
    return run(editor, actionId); // parâmetros a mais numa ação que não os usa são ignorados
}

} // namespace take::placar::MatchCommands
