#include "InputBinding.h"

#include "MapValues.h"

#include <QColor>

#include <utility>

namespace fourclip::placar {

namespace {

const QString VersionKey = QStringLiteral("version");
const QString MatchKey = QStringLiteral("match");
const QString GameKey = QStringLiteral("game");
const QString SetupKey = QStringLiteral("setup");
const QString HomeKey = QStringLiteral("home");
const QString AwayKey = QStringLiteral("away");
const QString UidKey = QStringLiteral("uid");
const QString RevisionKey = QStringLiteral("revision");

qint64 revisionOf(const QVariantMap &game)
{
    return MapValues::nonNegative(game.value(RevisionKey), 0);
}

} // namespace

std::optional<DraftGame> DraftGame::fromState(const QVariantMap &state)
{
    if (!state.contains(SetupKey))
        return std::nullopt;
    DraftGame draft;
    draft.setup = GameSetup::fromMap(state.value(SetupKey).toMap());
    draft.teams = {teamOf(state.value(HomeKey).toMap()), teamOf(state.value(AwayKey).toMap())};
    return draft;
}

Team DraftGame::teamOf(const QVariantMap &map)
{
    return Team {map.value(QStringLiteral("name")).toString().trimmed(),
                 map.value(QStringLiteral("short")).toString().trimmed(),
                 QColor::fromString(map.value(QStringLiteral("color")).toString())};
}

InputBinding InputBinding::fromState(const QVariantMap &state)
{
    InputBinding binding;
    binding.look = ScoreboardLook::fromMap(state);
    binding.game = state.value(GameKey).toMap();
    binding.draft = DraftGame::fromState(state);
    return binding;
}

QVariantMap InputBinding::toState(const QVariantMap &currentGame) const
{
    QVariantMap state = look.toMap();
    state.insert(VersionKey, Version);
    state.insert(MatchKey, MainMatch);
    if (!currentGame.isEmpty())
        state.insert(GameKey, currentGame);
    return state;
}

QList<InputId> InputBindings::reset(const QList<plugin::InputRef> &refs)
{
    QHash<InputId, InputBinding> next;
    QList<InputId> order;
    for (const plugin::InputRef &ref : refs) {
        next.insert(ref.id, InputBinding::fromState(ref.state));
        order.append(ref.id);
    }
    QList<InputId> gone;
    for (InputId input : std::as_const(m_order)) {
        if (!next.contains(input))
            gone.append(input);
    }
    m_bindings = next;
    m_order = order;
    return gone;
}

const InputBinding &InputBindings::binding(InputId input) const
{
    static const InputBinding Empty;
    const auto found = m_bindings.constFind(input);
    return found == m_bindings.cend() ? Empty : *found;
}

ScoreboardLook InputBindings::lookOf(InputId input) const
{
    return binding(input).look;
}

void InputBindings::setLook(InputId input, const ScoreboardLook &look)
{
    const auto found = m_bindings.find(input);
    if (found != m_bindings.end())
        found->look = look;
}

QVariantMap InputBindings::newestGame() const
{
    QVariantMap newest;
    for (InputId input : m_order) {
        const QVariantMap &game = binding(input).game;
        if (!game.isEmpty() && (newest.isEmpty() || revisionOf(game) > revisionOf(newest)))
            newest = game;
    }
    return newest;
}

bool InputBindings::carriesGame(const QString &uid) const
{
    for (const InputBinding &binding : m_bindings) {
        if (!uid.isEmpty() && binding.game.value(UidKey).toString() == uid)
            return true;
    }
    return false;
}

std::optional<DraftGame> InputBindings::firstDraft() const
{
    for (InputId input : m_order) {
        if (const std::optional<DraftGame> &draft = binding(input).draft)
            return draft;
    }
    return std::nullopt;
}

} // namespace fourclip::placar
