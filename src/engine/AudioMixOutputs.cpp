#include "AudioMixOutputs.h"

#include "AudioRing.h"
#include "Logging.h"

#include <algorithm>
#include <utility>

namespace fourclip {

AudioMixOutputs::AudioMixOutputs(AudioSinkFactory sinks, TapFactory taps, int sampleRate, InputTapFactory inputTaps)
    : m_sinks(std::move(sinks))
    , m_taps(std::move(taps))
    , m_inputTaps(std::move(inputTaps))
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

void AudioMixOutputs::setSolo(const AudioOutputRoute &route, InputId input)
{
    const Solo previous = m_solo;
    m_solo = input == NoInput ? Solo{} : Solo{route, input};
    if (m_solo == previous)
        return;
    QList<AudioOutputRoute> touched; // a rota que volta à mixagem e a que entra em solo
    if (previous.input != NoInput)
        touched.append(previous.route);
    if (m_solo.input != NoInput && !touched.contains(m_solo.route))
        touched.append(m_solo.route);
    for (const AudioOutputRoute &touchedRoute : std::as_const(touched))
        retap(touchedRoute);
}

void AudioMixOutputs::suspendSolo()
{
    if (m_solo.input == NoInput || m_soloSuspended)
        return;
    m_soloSuspended = true;
    retap(m_solo.route);
}

void AudioMixOutputs::resumeSolo()
{
    if (!m_soloSuspended)
        return;
    m_soloSuspended = false;
    if (m_solo.input != NoInput)
        retap(m_solo.route);
}

AudioMixOutputs::Output *AudioMixOutputs::find(const AudioOutputRoute &route) const
{
    for (const std::unique_ptr<Output> &output : m_outputs) {
        if (output->route == route)
            return output.get();
    }
    return nullptr;
}

// Solta a captura antiga antes de criar a nova: o anel tem um produtor só (nunca duas
// capturas escrevendo nele ao mesmo tempo). O que já estava no anel toca até o fim; quem
// descarta é só o consumidor.
void AudioMixOutputs::retap(const AudioOutputRoute &route)
{
    Output *output = find(route);
    if (!output)
        return;
    output->tap.reset();
    output->tap = makeTap(route, *output->ring);
}

std::unique_ptr<AudioTap> AudioMixOutputs::makeTap(const AudioOutputRoute &route, AudioRing &ring) const
{
    if (m_solo.input != NoInput && m_solo.route == route) {
        if (m_soloSuspended || !m_inputTaps)
            return nullptr;
        return m_inputTaps(m_solo.input, ring);
    }
    return m_taps ? m_taps(route.mix, ring) : nullptr;
}

std::unique_ptr<AudioMixOutputs::Output> AudioMixOutputs::create(const AudioOutputRoute &route) const
{
    auto output = std::make_unique<Output>();
    output->route = route;
    output->ring = std::make_unique<AudioRing>(RingFrames);
    output->sink = m_sinks ? m_sinks() : std::make_unique<NullAudioSink>();
    open(*output);
    output->tap = makeTap(route, *output->ring);
    return output;
}

void AudioMixOutputs::open(Output &output) const
{
    if (!output.sink->open(output.route.device, output.ring.get(), m_sampleRate))
        qCWarning(lcEngine) << "Mixagem" << AudioMixes::letter(output.route.mix) << "sem saída em" << output.route.device;
}

} // namespace fourclip
