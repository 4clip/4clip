#include "InputAudioController.h"

#include "Engine.h"
#include "InputAudioModel.h"
#include "InputAudioState.h"
#include "InputModel.h"
#include "InputStripFilterModel.h"
#include "Logging.h"

#include <QSettings>

#include <algorithm>
#include <cmath>

namespace fourclip {

namespace {

const QString FilterKey = QStringLiteral("mixer/inputFilter");

} // namespace

InputAudioController::InputAudioController(Parts parts, QObject *parent)
    : QObject(parent)
    , m_engine(parts.engine)
    , m_inputs(parts.inputs)
    , m_settings(parts.settings)
    , m_state(parts.state)
    , m_visible(new InputStripFilterModel(this))
{
    Q_ASSERT(parts.engine && parts.inputs && parts.strips && parts.state);
    connect(parts.state, &InputAudioState::statesChanged, this, &InputAudioController::warnLeaks);
    // Preset novo: os avisos de vazamento valem de novo.
    connect(parts.inputs, &QAbstractItemModel::modelReset, this, [this] { m_warned.clear(); });
    m_visible->setSourceModel(parts.strips);
    if (m_settings) {
        const int saved = m_settings->value(FilterKey, int(InputStripFilterModel::AllWithSound)).toInt();
        m_visible->setMode(InputStripFilterModel::Mode(std::clamp(saved, 0, int(InputStripFilterModel::NoStrips))));
    }
}

bool InputAudioController::alwaysOnAvailable() const
{
    return m_engine && m_engine->supportsAlwaysOnInputAudio();
}

void InputAudioController::setOnAir(bool onAir)
{
    m_onAir = onAir;
    warnLeaks();
}

int InputAudioController::stripFilter() const
{
    return int(m_visible->mode());
}

void InputAudioController::setStripFilter(int mode)
{
    if (mode < InputStripFilterModel::AllWithSound || mode > InputStripFilterModel::NoStrips || mode == stripFilter())
        return;
    m_visible->setMode(InputStripFilterModel::Mode(mode));
    if (m_settings)
        m_settings->setValue(FilterKey, mode);
    emit stripFilterChanged();
}

void InputAudioController::setVolume(int inputId, double db)
{
    const Input *input = m_inputs->find(inputId);
    if (!input)
        return;
    // Arredonda para 0,1 dB: o fader não repinta a lista (nem manda ao motor) a cada pixel.
    InputAudio audio = input->audio;
    audio.volumeDb = std::round(std::clamp(db, AudioVolume::MinDb, AudioVolume::MaxDb) * 10.0) / 10.0;
    apply(inputId, audio);
}

bool InputAudioController::setMode(int inputId, int mode)
{
    const Input *input = m_inputs->find(inputId);
    const auto wanted = InputAudio::Mode(mode);
    if (!input || (wanted != InputAudio::Mode::FollowVideo && wanted != InputAudio::Mode::AlwaysOn))
        return false;
    if (wanted == InputAudio::Mode::AlwaysOn && !alwaysOnAvailable())
        return false;
    // Tocando fora do ar (o som ainda não sai) e algo no ar: virar "Sempre ligado" soltaria o som
    // na transmissão de repente. Entra mudo; o operador tira quando quiser.
    const bool wouldLeak = wanted == InputAudio::Mode::AlwaysOn && m_onAir
                           && m_state->state(inputId) == InputSound::Held;
    InputAudio audio = input->audio;
    audio.mode = wanted;
    if (wouldLeak)
        muteToAvoidLeak(inputId);
    apply(inputId, audio);
    return true;
}

void InputAudioController::muteToAvoidLeak(InputId input)
{
    if (!m_inputs->find(input)->muted) {
        m_inputs->toggleMute(input);
        m_engine->setInputMuted(input, true);
    }
    m_warned.insert(input); // já sabe: não avisa de novo quando ele soar
    emit enteredMuted(input);
    emit noticeRaised(tr("Entrou mudo para não vazar na transmissão. Tire o mudo quando quiser."));
}

// Um "Sempre ligado" soando fora do program com algo no ar: uma vez por input.
void InputAudioController::warnLeaks()
{
    if (!m_onAir)
        return;
    for (const Input &input : m_inputs->inputs()) {
        if (input.audio.mode != InputAudio::Mode::AlwaysOn || m_warned.contains(input.id)
            || !m_state->isOffScreen(input.id))
            continue;
        m_warned.insert(input.id);
        emit noticeRaised(tr("%1 está tocando na transmissão sem estar na tela.").arg(input.name));
    }
}

void InputAudioController::apply(InputId input, const InputAudio &audio)
{
    const Input *current = m_inputs->find(input);
    if (!current || current->audio == audio)
        return;
    m_inputs->setAudio(input, audio);
    m_engine->setInputAudio(input, audio);
    qCDebug(lcApp) << "Som do input" << input << "volume" << audio.volumeDb << "modo" << int(audio.mode);
}

} // namespace fourclip
