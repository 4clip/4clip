#include "BusOutputUse.h"

#include "AudioMixes.h"

#include <utility>

namespace fourclip {

BusOutputUse::BusOutputUse(const Parts &parts, QObject *parent)
    : QObject(parent)
    , m_streaming(parts.streaming)
    , m_recording(parts.recording)
    , m_output(parts.output)
    , m_multiCorder(parts.multiCorder)
    , m_replay(parts.replay)
{
    Q_ASSERT(parts.streaming && parts.recording && parts.output && parts.multiCorder && parts.replay);
    connect(m_streaming, &StreamingController::changed, this, &BusOutputUse::refresh);
    connect(m_recording, &RecordingController::changed, this, &BusOutputUse::refresh);
    m_busUse = computeUse();
}

QString BusOutputUse::deactivationRefusal(int mix) const
{
    if (!AudioMixes::isBus(mix))
        return {};
    const QString letter = AudioMixes::letter(mix);
    if (streamingOnAirUses(mix))
        return tr("O bus %1 leva o som da transmissão no ar. Pare a transmissão antes de desligá-lo.").arg(letter);
    if (recordingOnAirUses(mix))
        return tr("O bus %1 leva o som da gravação no ar. Pare a gravação, o MultiCorder e o replay antes de "
                  "desligá-lo.")
            .arg(letter);
    return {};
}

void BusOutputUse::refresh()
{
    QVariantList next = computeUse();
    if (next == m_busUse)
        return;
    m_busUse = std::move(next);
    emit changed();
}

QVariantList BusOutputUse::computeUse() const
{
    QVariantList list;
    for (int mix = AudioMixes::FirstBus; mix < AudioMixes::Count; ++mix) {
        list.append(QVariantMap{{QStringLiteral("letter"), AudioMixes::letter(mix)},
                                {QStringLiteral("mix"), mix},
                                {QStringLiteral("streaming"), streamingChose(mix)},
                                {QStringLiteral("recording"), recordingChose(mix)}});
    }
    return list;
}

bool BusOutputUse::streamingChose(int mix) const
{
    return m_streaming && m_streaming->settings().chosenMixes().contains(mix);
}

bool BusOutputUse::recordingChose(int mix) const
{
    return m_recording && m_recording->settings().audioMix == mix;
}

// A trava olha a mixagem que foi ao ar (guardada na partida), não a escolha atual: trocar a
// escolha no ar não muda o encoder, que continua lendo o bus.
bool BusOutputUse::streamingOnAirUses(int mix) const
{
    return m_output && m_output->streaming() && m_output->streamingMixes().contains(mix);
}

// Gravação, MultiCorder e replay: cada um com a mixagem da sua partida.
bool BusOutputUse::recordingOnAirUses(int mix) const
{
    return (m_output && m_output->recording() && m_output->recordingMix() == mix)
           || (m_multiCorder && m_multiCorder->active() && m_multiCorder->audioMix() == mix)
           || (m_replay && m_replay->active() && m_replay->audioMix() == mix);
}

} // namespace fourclip
