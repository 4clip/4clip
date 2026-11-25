#include "HeadphonesSolo.h"

#include "AudioSettingsController.h"
#include "Engine.h"
#include "InputModel.h"
#include "Logging.h"

namespace fourclip {

HeadphonesSolo::HeadphonesSolo(Engine *engine, const InputModel *inputs, const AudioSettingsController *settings,
                               QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_inputs(inputs)
    , m_settings(settings)
    , m_route(settings->settings().soloRoute())
{
    Q_ASSERT(engine && inputs && settings);
    connect(settings, &AudioSettingsController::changed, this, &HeadphonesSolo::followSettings);
    connect(inputs, &InputModel::dataChanged, this, &HeadphonesSolo::revalidate);
    connect(inputs, &InputModel::rowsRemoved, this, &HeadphonesSolo::revalidate);
    // Outro preset: os ids se repetem entre projetos, então o input de mesmo id é outro.
    connect(inputs, &InputModel::modelReset, this, &HeadphonesSolo::reset);
}

bool HeadphonesSolo::accepts(InputId inputId) const
{
    const Input *input = m_inputs ? m_inputs->find(inputId) : nullptr;
    return input && InputKind::hasAudio(input->kind);
}

bool HeadphonesSolo::setSolo(int inputId, bool on)
{
    if (!on) {
        if (inputId == m_input)
            select(NoInput);
        return true;
    }
    if (!available() || !accepts(inputId)) {
        qCDebug(lcApp) << "Solo nos fones recusado para o input" << inputId;
        return false;
    }
    select(inputId);
    return true;
}

void HeadphonesSolo::reset()
{
    select(NoInput);
}

void HeadphonesSolo::select(InputId inputId)
{
    if (inputId == m_input)
        return;
    m_input = inputId;
    if (m_engine && m_route)
        m_engine->setAudioSolo(*m_route, m_input);
    qCInfo(lcApp) << "Solo nos fones:" << m_input;
    emit changed();
}

// Fones em outro dispositivo ou mixagem: o solo vai junto (o motor devolve a rota antiga à
// mixagem dela). Sem fones: a rota antiga volta à mixagem e o solo sai.
void HeadphonesSolo::followSettings()
{
    const std::optional<AudioOutputRoute> route = m_settings ? m_settings->settings().soloRoute() : std::nullopt;
    if (route == m_route)
        return;
    const std::optional<AudioOutputRoute> previous = m_route;
    const InputId previousInput = m_input;
    m_route = route;
    if (m_input != NoInput && m_engine)
        m_engine->setAudioSolo(m_route ? *m_route : *previous, m_route ? m_input : NoInput);
    if (!m_route)
        m_input = NoInput;
    if (previous.has_value() != m_route.has_value() || previousInput != m_input)
        emit changed();
}

void HeadphonesSolo::revalidate()
{
    if (m_input != NoInput && !accepts(m_input))
        select(NoInput);
}

} // namespace fourclip
