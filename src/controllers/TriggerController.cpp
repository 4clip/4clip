#include "TriggerController.h"

#include "InputModel.h"
#include "Logging.h"
#include "OutputController.h"
#include "OverlayController.h"
#include "PluginActions.h"
#include "SwitcherController.h"
#include "WebhookTriggers.h"

namespace fourclip {

namespace {

bool validChannel(int channel)
{
    return channel >= 0 && channel < OverlayChannelCount;
}

} // namespace

TriggerController::TriggerController(InputModel *inputs, SwitcherController *switcher, OverlayController *overlays,
                                     OutputController *output, QObject *parent)
    : QObject(parent)
    , m_inputs(inputs)
    , m_switcher(switcher)
    , m_overlays(overlays)
    , m_output(output)
    , m_lastProgram(switcher->programId())
{
    Q_ASSERT(inputs && switcher && overlays && output);
    connect(switcher, &SwitcherController::programIdChanged, this, &TriggerController::onProgramChanged);
}

void TriggerController::reset(InputId program)
{
    m_lastProgram = m_inputs->contains(program) ? program : NoInput;
}

// Primeiro o que saiu do ar, depois o que entrou: um overlay desligado por quem saiu
// pode ser religado por quem entrou.
void TriggerController::onProgramChanged()
{
    const InputId previous = m_lastProgram;
    const InputId current = m_switcher->programId();
    if (previous == current)
        return;
    m_lastProgram = current;
    runTriggersOf(previous, Trigger::When::OffAir);
    runTriggersOf(current, Trigger::When::OnAir);
}

void TriggerController::runTriggersOf(InputId input, Trigger::When when)
{
    const Input *found = m_inputs->find(input);
    if (!found)
        return;
    // Cópia: as ações não devem depender do input continuar no modelo.
    const QList<Trigger> triggers = found->triggers;
    for (const Trigger &trigger : triggers) {
        if (trigger.when == when)
            run(trigger, input);
    }
}

void TriggerController::run(const Trigger &trigger, InputId owner)
{
    switch (trigger.action) {
    case Trigger::Action::OverlayIn:
        showOverlay(trigger.channel, trigger.input);
        break;
    case Trigger::Action::OverlayOut:
        clearOverlay(trigger.channel);
        break;
    case Trigger::Action::StartRecording:
        setRecording(true);
        break;
    case Trigger::Action::StopRecording:
        setRecording(false);
        break;
    case Trigger::Action::PluginAction:
        if (m_plugins) {
            qCInfo(lcSwitcher) << "Gatilho: ação de plugin" << trigger.pluginAction;
            m_plugins->runAction(trigger.pluginAction, m_inputs->contains(trigger.input) ? trigger.input : NoInput);
        }
        break;
    case Trigger::Action::SendWebhook:
        sendWebhook(trigger, owner);
        break;
    }
}

// O webhook é do computador: um preset aberto em outra máquina pode citar um que não existe.
void TriggerController::sendWebhook(const Trigger &trigger, InputId owner)
{
    if (!m_webhooks || !m_webhooks->hasWebhook(trigger.webhook))
        return;
    qCInfo(lcSwitcher) << "Gatilho: webhook" << trigger.webhook;
    m_webhooks->sendTrigger(trigger.webhook, owner, trigger.when);
}

// OverlayController só tem toggle: chamar apenas quando o input ainda não está no canal.
void TriggerController::showOverlay(int channel, InputId input)
{
    if (!validChannel(channel) || !m_inputs->contains(input))
        return;
    if (m_overlays->channels()[std::size_t(channel)] == input)
        return;
    qCInfo(lcSwitcher) << "Gatilho: overlay" << channel + 1 << "liga input" << input;
    m_overlays->toggle(channel, input);
}

void TriggerController::clearOverlay(int channel)
{
    if (!validChannel(channel))
        return;
    qCInfo(lcSwitcher) << "Gatilho: overlay" << channel + 1 << "desliga";
    m_overlays->clear(channel);
}

void TriggerController::setRecording(bool on)
{
    if (m_output->recording() == on)
        return;
    qCInfo(lcSwitcher) << "Gatilho: gravação" << on;
    m_output->toggleRecording();
}

} // namespace fourclip
