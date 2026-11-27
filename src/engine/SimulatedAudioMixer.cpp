#include "SimulatedAudioMixer.h"

#include <QCoreApplication>
#include <QRandomGenerator>

#include <algorithm>

namespace fourclip {

namespace {

constexpr double SilenceDb = -60.0;
constexpr double QuietDb = -36.0;
constexpr double LoudDb = -4.0;
constexpr double Smoothing = 0.35;

double randomBetween(double low, double high)
{
    return low + QRandomGenerator::global()->generateDouble() * (high - low);
}

} // namespace

void SimulatedAudioMixer::load(const QList<AudioChannel> &channels)
{
    m_meters.clear();
    for (const AudioChannel &channel : channels)
        add(channel);
}

void SimulatedAudioMixer::add(const AudioChannel &channel)
{
    remove(channel.id);
    m_meters.append({channel.id, SilenceDb, SilenceDb, channel.muted});
}

void SimulatedAudioMixer::remove(AudioChannelId channel)
{
    m_meters.removeIf([channel](const Meter &meter) { return meter.id == channel; });
}

void SimulatedAudioMixer::setMuted(AudioChannelId channel, bool muted)
{
    for (Meter &meter : m_meters) {
        if (meter.id == channel)
            meter.muted = muted;
    }
}

void SimulatedAudioMixer::tick(const LevelsCallback &report)
{
    for (Meter &meter : m_meters) {
        // Passeio aleatório suave entre -36 e -4 dBFS, como fala ou música.
        // Canal mudo continua medindo (como no vMix); a interface só esmaece.
        meter.left += (randomBetween(QuietDb, LoudDb) - meter.left) * Smoothing;
        meter.right += (randomBetween(QuietDb, LoudDb) - meter.right) * Smoothing;
        report(meter.id, meter.left, meter.right);
    }
}

QList<AudioDeviceLevel> SimulatedAudioMixer::probeLevels() const
{
    QList<AudioDeviceLevel> levels;
    for (const QString &device : m_probed) {
        const bool speaking = device == m_probed.constFirst();
        levels.append({device, speaking ? randomBetween(QuietDb, LoudDb) : SilenceDb});
    }
    return levels;
}

QList<AudioInputDevice> SimulatedAudioMixer::devices()
{
    return {{QStringLiteral("sim-mic"), tr("Microfone simulado"), 1, true, true},
            {QStringLiteral("sim-usb"), tr("Interface USB simulada"), 2, false, false},
            {QStringLiteral("sim-iface"), tr("Interface de 4 entradas simulada"), 4, false, false}};
}

} // namespace fourclip
