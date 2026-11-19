#include "ShortcutRunner.h"

#include "InputModel.h"
#include "MediaController.h"
#include "MultiCorderController.h"
#include "OutputController.h"
#include "OverlayController.h"
#include "PluginActions.h"
#include "ReplayController.h"
#include "SwitcherController.h"

namespace take {

ShortcutRunner::ShortcutRunner(Parts parts, QObject *parent)
    : QObject(parent)
    , m_parts(parts)
{
    Q_ASSERT(parts.inputs && parts.switcher && parts.overlays && parts.output && parts.media);
}

bool ShortcutRunner::run(const Shortcut &shortcut)
{
    SwitcherController *switcher = m_parts.switcher;
    switch (shortcut.action) {
    case Shortcut::Action::Cut: switcher->cut(); return true;
    case Shortcut::Action::QuickPlay: switcher->quickPlay(); return true;
    case Shortcut::Action::Transition: return runTransition(shortcut.transition);
    case Shortcut::Action::PreviewInput:
    case Shortcut::Action::CutInput:
    case Shortcut::Action::TakeInput: return runInputAction(shortcut);
    case Shortcut::Action::OverlayToggle: return toggleOverlay(shortcut);
    case Shortcut::Action::NextItem: return stepOnAir(+1);
    case Shortcut::Action::PreviousItem: return stepOnAir(-1);
    case Shortcut::Action::FadeToBlack: switcher->toggleFadeToBlack(); return true;
    case Shortcut::Action::ToggleRecording:
        return toggleOutput(m_parts.output->recording(), QStringLiteral("recording"));
    case Shortcut::Action::ToggleStreaming:
        return toggleOutput(m_parts.output->streaming(), QStringLiteral("streaming"));
    case Shortcut::Action::ShowShortcuts: emit cheatSheetRequested(); return true;
    case Shortcut::Action::PluginAction: return runPluginAction(shortcut);
    case Shortcut::Action::SaveReplay: return saveReplay();
    case Shortcut::Action::ToggleMultiCorder: return toggleMultiCorder();
    }
    return false;
}

// Pelo nome do botão ("Stinger 2") ou só do tipo, como os atalhos gravados antes da numeração
// ("Stinger" = o primeiro Stinger). Um botão que mudou de tipo leva o nome junto: o atalho de
// "Merge" não faz nada se nenhum botão é Merge.
bool ShortcutRunner::runTransition(const QString &name)
{
    if (!m_parts.switcher->hasTransition(name))
        return false;
    m_parts.switcher->runTransition(name);
    return true;
}

InputId ShortcutRunner::targetInput(const Shortcut &shortcut) const
{
    if (shortcut.input != NoInput)
        return m_parts.inputs->contains(shortcut.input) ? shortcut.input : NoInput;
    const QList<Input> &inputs = m_parts.inputs->inputs();
    const int row = shortcut.number - 1;
    return row >= 0 && row < inputs.size() ? inputs.at(row).id : NoInput;
}

bool ShortcutRunner::runInputAction(const Shortcut &shortcut)
{
    const InputId input = targetInput(shortcut);
    if (input == NoInput)
        return false;
    if (shortcut.action == Shortcut::Action::PreviewInput)
        m_parts.switcher->selectPreview(input);
    else if (shortcut.action == Shortcut::Action::CutInput)
        m_parts.switcher->cutDirect(input);
    else
        m_parts.switcher->take(input);
    return true;
}

// Liga o input do atalho (ou o do preview) no overlay; se ele já está lá, desliga.
bool ShortcutRunner::toggleOverlay(const Shortcut &shortcut)
{
    const int channel = shortcut.number - 1;
    if (channel < 0 || channel >= OverlayChannelCount)
        return false;
    const InputId input = shortcut.input != NoInput ? targetInput(shortcut) : m_parts.switcher->previewId();
    if (input == NoInput) {
        // Sem input: desliga o canal se ele está ligado.
        if (m_parts.overlays->channels()[std::size_t(channel)] == NoInput)
            return false;
        m_parts.overlays->clear(channel);
        return true;
    }
    m_parts.overlays->toggle(channel, input);
    return true;
}

bool ShortcutRunner::stepOnAir(int delta)
{
    const InputId program = m_parts.switcher->programId();
    PluginActions *plugins = m_parts.plugins;
    if (plugins && plugins->step(program, delta))
        return true;
    const Input *input = m_parts.inputs->find(program);
    const bool sequence = input && (input->kind == InputKind::List || input->kind == InputKind::Slides);
    if (!sequence && plugins && plugins->step(NoInput, delta))
        return true;
    if (delta > 0)
        m_parts.media->next(program);
    else
        m_parts.media->previous(program);
    return true;
}

bool ShortcutRunner::runPluginAction(const Shortcut &shortcut)
{
    if (!m_parts.plugins)
        return false;
    const InputId input = shortcut.input != NoInput && !m_parts.inputs->contains(shortcut.input) ? NoInput
                                                                                                   : shortcut.input;
    return m_parts.plugins->runAction(shortcut.pluginAction, input);
}

bool ShortcutRunner::saveReplay()
{
    return m_parts.replay && m_parts.replay->save();
}

// Como gravar: ligar é na hora; parar (fecha os arquivos) pede confirmação.
bool ShortcutRunner::toggleMultiCorder()
{
    if (!m_parts.multiCorder)
        return false;
    if (m_parts.multiCorder->active()) {
        emit stopConfirmationRequested(QStringLiteral("multiCorder"));
        return true;
    }
    m_parts.multiCorder->start();
    return true;
}

bool ShortcutRunner::toggleOutput(bool active, const QString &output)
{
    if (active) {
        emit stopConfirmationRequested(output);
        return true;
    }
    if (output == QLatin1String("recording"))
        m_parts.output->toggleRecording();
    else
        m_parts.output->toggleStreaming();
    return true;
}

} // namespace take
