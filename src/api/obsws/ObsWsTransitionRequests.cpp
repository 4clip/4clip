#include "ObsWsTransitionRequests.h"

#include "ObsWsNames.h"
#include "TransitionsController.h"

#include <QJsonArray>

#include <array>
#include <utility>

namespace fourclip {

namespace {

const QString NameKey = QStringLiteral("transitionName");
const QString UuidKey = QStringLiteral("transitionUuid");
const QString DurationKey = QStringLiteral("transitionDuration");
constexpr int CurrentButton = 0;

// Os ids das transições do OBS que fazem o mesmo; o Merge não existe no OBS e ganha um do 4clip.
const std::array<std::pair<TransitionKind, QLatin1String>, 5> ObsKinds{{
    {TransitionKind::Cut, QLatin1String("cut_transition")},
    {TransitionKind::Fade, QLatin1String("fade_transition")},
    {TransitionKind::Merge, QLatin1String("fourclip_merge_transition")},
    {TransitionKind::Wipe, QLatin1String("wipe_transition")},
    {TransitionKind::Stinger, QLatin1String("obs_stinger_transition")},
}};

// Duração fixa no OBS: o Cut não tem e a do Stinger vem do vídeo.
bool isFixed(TransitionKind kind)
{
    return kind == TransitionKind::Cut || kind == TransitionKind::Stinger;
}

bool isConfigurable(TransitionKind kind)
{
    return kind == TransitionKind::Wipe || kind == TransitionKind::Stinger;
}

// As opções do botão no formato do preset (wipeDirection; ou o vídeo, o ponto de corte e a trilha
// do Stinger); null para os tipos sem opções.
QJsonValue settingsOf(const TransitionSpec &spec)
{
    if (spec.kind == TransitionKind::Wipe)
        return QJsonObject{{QStringLiteral("wipeDirection"), Transitions::directionName(spec.wipeDirection)}};
    if (spec.kind == TransitionKind::Stinger)
        return QJsonObject::fromVariantMap(spec.stinger.toMap());
    return QJsonValue::Null;
}

} // namespace

ObsWsTransitionRequests::ObsWsTransitionRequests(TransitionsController *transitions)
    : m_transitions(transitions)
{
}

void ObsWsTransitionRequests::registerIn(ObsWsRequests &table)
{
    if (!m_transitions)
        return;
    table.add(QStringLiteral("GetTransitionKindList"), ApiPermission::Read,
              [this](const ObsWsRequestData &, const ObsWsCall &) { return kindList(); });
    table.add(QStringLiteral("GetSceneTransitionList"), ApiPermission::Read,
              [this](const ObsWsRequestData &, const ObsWsCall &) { return list(); });
    table.add(QStringLiteral("GetCurrentSceneTransition"), ApiPermission::Read,
              [this](const ObsWsRequestData &, const ObsWsCall &) { return current(); });
    table.add(QStringLiteral("SetCurrentSceneTransition"), ApiPermission::Inputs,
              [this](const ObsWsRequestData &data, const ObsWsCall &) { return setCurrent(data); });
    table.add(QStringLiteral("SetCurrentSceneTransitionDuration"), ApiPermission::Inputs,
              [this](const ObsWsRequestData &data, const ObsWsCall &) { return setDuration(data); });
}

QString ObsWsTransitionRequests::obsKind(TransitionKind kind)
{
    for (const auto &[each, name] : ObsKinds) {
        if (each == kind)
            return QString(name);
    }
    return QStringLiteral("fade_transition");
}

QJsonObject ObsWsTransitionRequests::currentFields(const TransitionsController *transitions)
{
    if (!transitions)
        return {};
    const ObsWsNames names = ObsWsNames::transitions(transitions->names());
    const ObsWsNames::Entry *entry = names.at(CurrentButton);
    return {{NameKey, entry->name}, {UuidKey, entry->uuid}};
}

QJsonValue ObsWsTransitionRequests::currentDuration(const TransitionsController *transitions)
{
    if (!transitions)
        return QJsonValue::Null;
    const TransitionSpec spec = transitions->button(CurrentButton);
    return isFixed(spec.kind) ? QJsonValue(QJsonValue::Null) : QJsonValue(spec.durationMs);
}

ObsWsResult ObsWsTransitionRequests::kindList() const
{
    QJsonArray kinds;
    for (const auto &entry : ObsKinds)
        kinds.append(QString(entry.second));
    return ObsWsResult::success({{QStringLiteral("transitionKinds"), kinds}});
}

// Como no OBS: currentSceneTransitionName/Uuid/Kind e a lista na ordem dos botões.
ObsWsResult ObsWsTransitionRequests::list() const
{
    QJsonArray transitions;
    for (int index = 0; index < TransitionButtonCount; ++index)
        transitions.append(describe(index));
    const QJsonObject current = describe(CurrentButton);
    return ObsWsResult::success({
        {QStringLiteral("currentSceneTransitionName"), current.value(NameKey)},
        {QStringLiteral("currentSceneTransitionUuid"), current.value(UuidKey)},
        {QStringLiteral("currentSceneTransitionKind"), current.value(QStringLiteral("transitionKind"))},
        {QStringLiteral("transitions"), transitions},
    });
}

ObsWsResult ObsWsTransitionRequests::current() const
{
    QJsonObject data = describe(CurrentButton);
    data.insert(DurationKey, currentDuration(m_transitions));
    data.insert(QStringLiteral("transitionSettings"), settingsOf(m_transitions->button(CurrentButton)));
    return ObsWsResult::success(data);
}

ObsWsResult ObsWsTransitionRequests::setCurrent(const ObsWsRequestData &data)
{
    const ObsWsFound found = data.find(ObsWsNames::transitions(m_transitions->names()), NameKey, UuidKey);
    if (found.failure)
        return *found.failure;
    m_transitions->swapButtons(CurrentButton, found.row);
    return ObsWsResult::success();
}

// Dentro da faixa do OBS, a duração é ajustada aos limites do botão.
ObsWsResult ObsWsTransitionRequests::setDuration(const ObsWsRequestData &data)
{
    if (auto invalid = data.checkNumber(DurationKey, MinDurationMs, MaxDurationMs))
        return *invalid;
    if (isFixed(m_transitions->button(CurrentButton).kind))
        return ObsWsResult::failure(ObsWs::RequestStatus::InvalidResourceState,
                                    tr("A transição atual (%1) não tem duração ajustável.")
                                        .arg(m_transitions->nameAt(CurrentButton)));
    m_transitions->setDuration(CurrentButton, qRound(data.value(DurationKey).toDouble()));
    return ObsWsResult::success();
}

QJsonObject ObsWsTransitionRequests::describe(int index) const
{
    const ObsWsNames names = ObsWsNames::transitions(m_transitions->names());
    const ObsWsNames::Entry *entry = names.at(index);
    const TransitionKind kind = m_transitions->button(index).kind;
    return {
        {NameKey, entry->name},
        {UuidKey, entry->uuid},
        {QStringLiteral("transitionKind"), obsKind(kind)},
        {QStringLiteral("transitionFixed"), isFixed(kind)},
        {QStringLiteral("transitionConfigurable"), isConfigurable(kind)},
    };
}

} // namespace fourclip
