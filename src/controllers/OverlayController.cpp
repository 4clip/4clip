#include "OverlayController.h"

#include "InputModel.h"

namespace fourclip {

OverlayController::OverlayController(Engine *engine, const InputModel *inputs, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_inputs(inputs)
{
    Q_ASSERT(engine);
    Q_ASSERT(inputs);
}

void OverlayController::reset(const Channels &channels)
{
    for (int channel = 0; channel < OverlayChannelCount; ++channel) {
        const InputId input = channels[channel];
        m_channels[channel] = m_inputs->contains(input) ? input : NoInput;
        m_engine->setOverlay(channel, m_channels[channel]);
    }
    emit channelsChanged();
}

void OverlayController::forgetInput(InputId input)
{
    for (int channel = 0; channel < OverlayChannelCount; ++channel) {
        if (m_channels[channel] == input)
            clear(channel);
    }
}

void OverlayController::show(int channel, InputId input)
{
    if (!validChannel(channel) || !m_inputs->contains(input) || m_channels[channel] == input)
        return;
    m_channels[channel] = input;
    m_engine->setOverlay(channel, input);
    emit channelsChanged();
}

void OverlayController::toggle(int channel, int inputId)
{
    if (!validChannel(channel) || !m_inputs->contains(inputId))
        return;
    m_channels[channel] = (m_channels[channel] == inputId) ? NoInput : inputId;
    m_engine->setOverlay(channel, m_channels[channel]);
    emit channelsChanged();
}

void OverlayController::clear(int channel)
{
    if (!validChannel(channel) || m_channels[channel] == NoInput)
        return;
    m_channels[channel] = NoInput;
    m_engine->setOverlay(channel, NoInput);
    emit channelsChanged();
}

QVariantList OverlayController::channelsForQml() const
{
    QVariantList result;
    result.reserve(OverlayChannelCount);
    for (InputId input : m_channels)
        result.append(input);
    return result;
}

} // namespace fourclip
