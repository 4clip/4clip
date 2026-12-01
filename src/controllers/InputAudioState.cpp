#include "InputAudioState.h"

#include "InputAudioModel.h"
#include "InputMeterFeed.h"
#include "InputModel.h"
#include "OverlayController.h"
#include "SwitcherController.h"

#include <algorithm>

namespace fourclip {

InputAudioState::InputAudioState(Parts parts, QObject *parent)
    : QObject(parent)
    , m_inputs(parts.inputs)
    , m_switcher(parts.switcher)
    , m_overlays(parts.overlays)
    , m_meters(parts.meters)
    , m_strips(new InputAudioModel(parts.inputs, this))
{
    Q_ASSERT(parts.inputs && parts.switcher && parts.overlays && parts.meters);
    connect(m_strips, &QAbstractItemModel::modelReset, this, &InputAudioState::requestMeters);
    connect(m_strips, &QAbstractItemModel::modelReset, this, &InputAudioState::refresh);
    connect(parts.inputs, &QAbstractItemModel::dataChanged, this,
            [this](const QModelIndex &, const QModelIndex &, const QList<int> &roles) {
                static const QList<int> watched{InputModel::NameRole, InputModel::MutedRole, InputModel::AudioRole,
                                                InputModel::KindRole};
                if (roles.isEmpty()
                    || std::any_of(roles.cbegin(), roles.cend(), [](int r) { return watched.contains(r); }))
                    refresh();
            });
    connect(parts.switcher, &SwitcherController::programIdChanged, this, &InputAudioState::refresh);
    connect(parts.switcher, &SwitcherController::previewIdChanged, this, &InputAudioState::refresh);
    connect(parts.overlays, &OverlayController::channelsChanged, this, &InputAudioState::refresh);
    connect(parts.meters, &InputMeterFeed::levelsChanged, this, [this] {
        ++m_levelsRevision;
        emit levelsChanged();
        refresh();
    });
    requestMeters();
    refresh();
}

InputSound::State InputAudioState::state(InputId input) const
{
    const Input *found = m_inputs->find(input);
    return found ? InputSound::state(*found, contextOf(input)) : InputSound::Silent;
}

bool InputAudioState::isOffScreen(InputId input) const
{
    return InputSound::isOffScreen(state(input), contextOf(input));
}

double InputAudioState::levelLeftOf(int inputId) const
{
    return m_meters->level(inputId).leftDb;
}

double InputAudioState::levelRightOf(int inputId) const
{
    return m_meters->level(inputId).rightDb;
}

// O medidor de todo input com faixa: sem ele não dá para dizer "tocando".
void InputAudioState::requestMeters()
{
    m_meters->request(this, m_strips->ids());
}

void InputAudioState::refresh()
{
    QStringList onAir;
    int offScreen = 0;
    QList<int> states;
    for (const InputId id : m_strips->ids()) {
        const InputSound::Context context = contextOf(id);
        const InputSound::State current = state(id);
        const bool hidden = InputSound::isOffScreen(current, context);
        m_strips->setLive(id, {current, hidden, context.inProgram, m_switcher->previewId() == id, m_meters->level(id)});
        if (current == InputSound::OnAir)
            onAir.append(m_inputs->find(id)->name);
        offScreen += hidden ? 1 : 0;
        states.append(current * 2 + (hidden ? 1 : 0));
    }
    if (states != m_states) {
        m_states = states;
        ++m_revision;
        emit statesChanged();
    }
    if (onAir == m_onAir && offScreen == m_offScreen)
        return;
    m_onAir = onAir;
    m_offScreen = offScreen;
    emit summaryChanged();
}

InputSound::Context InputAudioState::contextOf(InputId input) const
{
    return {m_switcher->programId() == input, inOverlay(input), m_meters->level(input).hasAudio};
}

bool InputAudioState::inOverlay(InputId input) const
{
    const auto &channels = m_overlays->channels();
    return std::find(channels.cbegin(), channels.cend(), input) != channels.cend();
}

} // namespace fourclip
