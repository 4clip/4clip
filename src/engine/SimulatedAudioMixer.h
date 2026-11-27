#pragma once

#include "AudioChannel.h"
#include "AudioInputDevice.h"

#include <QCoreApplication>
#include <QList>
#include <QStringList>

#include <functional>

namespace fourclip {

// Áudio do motor simulado: níveis plausíveis por canal (pelo id) e na escuta de aparelhos, e
// uma lista fixa de aparelhos de entrada para o "Novo canal de áudio" funcionar sem a libobs.
class SimulatedAudioMixer
{
    Q_DECLARE_TR_FUNCTIONS(SimulatedAudioMixer)

public:
    using LevelsCallback = std::function<void(AudioChannelId channel, double leftDb, double rightDb)>;

    void load(const QList<AudioChannel> &channels);
    void add(const AudioChannel &channel);
    void remove(AudioChannelId channel);
    void setMuted(AudioChannelId channel, bool muted);

    // Um passo do medidor de todos os canais.
    void tick(const LevelsCallback &report);

    void setProbed(const QStringList &devices) { m_probed = devices; }
    bool isProbing() const { return !m_probed.isEmpty(); }
    // Um passo da escuta: só o primeiro aparelho escutado "tem som" (como alguém falando nele).
    QList<AudioDeviceLevel> probeLevels() const;

    static QList<AudioInputDevice> devices();

private:
    struct Meter
    {
        AudioChannelId id = NoAudioChannel;
        double left = -60.0;
        double right = -60.0;
        bool muted = false;
    };

    QList<Meter> m_meters;
    QStringList m_probed;
};

} // namespace fourclip
