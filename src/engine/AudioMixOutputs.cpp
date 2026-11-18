#include "AudioMixOutputs.h"

#include "AudioRing.h"
#include "Logging.h"

#include <algorithm>
#include <utility>

namespace take {

AudioMixOutputs::AudioMixOutputs(AudioSinkFactory sinks, TapFactory taps, int sampleRate)
    : m_sinks(std::move(sinks))
    , m_taps(std::move(taps))
    , m_sampleRate(sampleRate)
{
}

AudioMixOutputs::~AudioMixOutputs() = default;

void AudioMixOutputs::apply(const QList<AudioOutputRoute> &routes)
{
    std::vector<std::unique_ptr<Output>> next;
    for (const AudioOutputRoute &route : routes) {
        const auto kept = std::find_if(m_outputs.begin(), m_outputs.end(), [&](const std::unique_ptr<Output> &output) {
            return output && output->route == route;
        });
        if (kept != m_outputs.end())
            next.push_back(std::move(*kept));
        else
            next.push_back(create(route));
    }
    m_outputs = std::move(next); // as que sobraram fecham aqui (captura, porta, anel)
}

void AudioMixOutputs::reopen(const QStringList &devices)
{
    for (const std::unique_ptr<Output> &output : m_outputs) {
        if (!devices.contains(output->route.device))
            continue;
        output->sink->close();
        open(*output);
    }
}

QList<AudioOutputRoute> AudioMixOutputs::routes() const
{
    QList<AudioOutputRoute> result;
    for (const std::unique_ptr<Output> &output : m_outputs)
        result.append(output->route);
    return result;
}

QList<AudioOutputRoute> AudioMixOutputs::playing() const
{
    QList<AudioOutputRoute> result;
    for (const std::unique_ptr<Output> &output : m_outputs) {
        if (output->sink->isOpen())
            result.append(output->route);
    }
    return result;
}

QList<AudioOutputRoute> AudioMixOutputs::silent() const
{
    QList<AudioOutputRoute> result;
    for (const std::unique_ptr<Output> &output : m_outputs) {
        if (!output->sink->isOpen())
            result.append(output->route);
    }
    return result;
}

std::unique_ptr<AudioMixOutputs::Output> AudioMixOutputs::create(const AudioOutputRoute &route) const
{
    auto output = std::make_unique<Output>();
    output->route = route;
    output->ring = std::make_unique<AudioRing>(RingFrames);
    output->sink = m_sinks ? m_sinks() : std::make_unique<NullAudioSink>();
    open(*output);
    if (m_taps)
        output->tap = m_taps(route.mix, *output->ring);
    return output;
}

void AudioMixOutputs::open(Output &output) const
{
    if (!output.sink->open(output.route.device, output.ring.get(), m_sampleRate))
        qCWarning(lcEngine) << "Mixagem" << AudioMixes::letter(output.route.mix) << "sem saída em" << output.route.device;
}

} // namespace take
