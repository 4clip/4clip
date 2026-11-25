#include "SwitcherWebhookEvents.h"

#include "ApiState.h"
#include "InputModel.h"
#include "SwitcherController.h"
#include "WebhookPayloads.h"

namespace fourclip {

namespace {

const QString InputKey = QStringLiteral("input");
const QString InputsKey = QStringLiteral("inputs");
const QString OverlaysKey = QStringLiteral("overlays");

QList<InputId> overlayIds(const QJsonArray &overlays)
{
    QList<InputId> ids;
    for (const QJsonValue &overlay : overlays)
        ids.append(WebhookPayloads::idOf(overlay));
    return ids;
}

} // namespace

SwitcherWebhookEvents::SwitcherWebhookEvents(
    ApiState *state, InputModel *inputs, const SwitcherController *switcher, QObject *parent)
    : QObject(parent)
    , m_state(state)
    , m_inputs(inputs)
    , m_switcher(switcher)
{
    Q_ASSERT(state && inputs && switcher);
    resume();
    connect(state, &ApiState::eventOccurred, this, &SwitcherWebhookEvents::onStateEvent);
}

void SwitcherWebhookEvents::resume()
{
    const QJsonObject state = m_state->state();
    m_program = WebhookPayloads::idOf(state.value(QStringLiteral("program")));
    m_preview = WebhookPayloads::idOf(state.value(QStringLiteral("preview")));
    m_overlays = overlayIds(state.value(OverlaysKey).toArray());
    rememberInputs(state.value(InputsKey).toArray());
    m_paused = false;
}

void SwitcherWebhookEvents::onStateEvent(const QString &name, const QJsonObject &data)
{
    if (m_paused)
        return;
    if (name == QLatin1String("program"))
        onProgram(WebhookPayloads::idOf(data.value(InputKey)));
    else if (name == QLatin1String("preview"))
        onPreview(WebhookPayloads::idOf(data.value(InputKey)));
    else if (name == OverlaysKey)
        onOverlays(data.value(OverlaysKey).toArray());
    else if (name == InputsKey)
        onInputs(data.value(InputsKey).toArray());
}

// Program vazio (input apagado) não é "entrou no ar".
void SwitcherWebhookEvents::onProgram(InputId current)
{
    const InputId previous = m_program;
    m_program = current;
    if (current == previous || current == NoInput)
        return;
    emit occurred(QStringLiteral("input.program"), programData(current, previous));
}

// Quando o program muda, lastTransition já é a que o levou ao ar ("Cut" no CUT e no cutDirect).
// transition é o tipo ("fade", "stinger"...: valores fixos para quem filtra) e transition_name o
// nome do botão ("Stinger 2"; o tipo quando veio da transição própria do input). duration_ms é a
// configurada: na T-bar o tempo real foi a mão do operador, e no Stinger ele vem do vídeo.
QJsonObject SwitcherWebhookEvents::programData(InputId current, InputId previous) const
{
    const TransitionSpec &spec = m_switcher->lastTransitionSpec();
    return {{InputKey, describe(current)}, {QStringLiteral("previous"), describe(previous)},
        {QStringLiteral("transition"), Transitions::kindName(spec.kind).toLower()},
        {QStringLiteral("transition_name"), m_switcher->lastTransition()},
        {QStringLiteral("duration_ms"), spec.durationMs}};
}

void SwitcherWebhookEvents::onPreview(InputId current)
{
    const InputId previous = m_preview;
    m_preview = current;
    if (current != previous && current != NoInput)
        emit occurred(QStringLiteral("input.preview"), {{InputKey, describe(current)}});
}

void SwitcherWebhookEvents::onOverlays(const QJsonArray &overlays)
{
    const QList<InputId> previous = m_overlays;
    m_overlays = overlayIds(overlays);
    for (qsizetype channel = 0; channel < m_overlays.size(); ++channel) {
        const InputId before = channel < previous.size() ? previous.at(channel) : NoInput;
        const InputId now = m_overlays.at(channel);
        if (before == now)
            continue;
        const int number = int(channel) + 1;
        if (before != NoInput)
            emit occurred(
                QStringLiteral("overlay.off"), {{QStringLiteral("overlay"), number}, {InputKey, describe(before)}});
        if (now != NoInput)
            emit occurred(
                QStringLiteral("overlay.on"), {{QStringLiteral("overlay"), number}, {InputKey, describe(now)}});
    }
}

void SwitcherWebhookEvents::onInputs(const QJsonArray &inputs)
{
    const QHash<InputId, QJsonObject> previous = m_known;
    rememberInputs(inputs);
    for (auto it = previous.cbegin(); it != previous.cend(); ++it) {
        if (!m_known.contains(it.key()))
            emit occurred(QStringLiteral("input.removed"), {{InputKey, it.value()}});
    }
    for (const QJsonValue &input : inputs) {
        const InputId id = WebhookPayloads::idOf(input);
        if (!previous.contains(id))
            emit occurred(QStringLiteral("input.added"), {{InputKey, describe(id)}});
    }
}

void SwitcherWebhookEvents::rememberInputs(const QJsonArray &inputs)
{
    m_known.clear();
    for (const QJsonValue &input : inputs) {
        QJsonObject item = WebhookPayloads::fromApiInput(input.toObject());
        item.remove(QStringLiteral("state"));
        item.remove(QStringLiteral("signal"));
        item.remove(QStringLiteral("reason"));
        m_known.insert(WebhookPayloads::idOf(item), item);
    }
}

QJsonValue SwitcherWebhookEvents::describe(InputId id) const
{
    const QJsonValue live = WebhookPayloads::input(*m_inputs, id);
    if (!live.isNull())
        return live;
    return m_known.contains(id) ? QJsonValue(m_known.value(id)) : QJsonValue(QJsonValue::Null);
}

} // namespace fourclip
