#pragma once

#include "Project.h"

#include <QList>

#include <obs.hpp>

#include <atomic>
#include <functional>
#include <memory>
#include <vector>

namespace take {

// Canais do mixer na libobs: cada canal com dispositivo vira uma fonte de captura de
// áudio com medidor. O Master não tem fonte: o volume e o mudo dele são aplicados em
// todos os canais, e o medidor dele mostra o canal mais alto.
class ObsAudioMixer
{
public:
    // Níveis de um canal, em dBFS. Atenção: chega na thread de áudio da libobs.
    using LevelsCallback = std::function<void(int channel, double leftDb, double rightDb)>;

    explicit ObsAudioMixer(LevelsCallback onLevels);
    ~ObsAudioMixer();
    ObsAudioMixer(const ObsAudioMixer &) = delete;
    ObsAudioMixer &operator=(const ObsAudioMixer &) = delete;

    // Devolve os nomes dos canais cujo dispositivo não foi encontrado.
    QStringList load(const QList<AudioChannel> &channels);
    void clear();

    void setVolume(int channel, double db);
    void setMuted(int channel, bool muted);

private:
    struct Strip
    {
        ObsAudioMixer *owner = nullptr;
        int index = 0;
        uint32_t outputChannel = 0;
        double volumeDb = 0.0;
        bool muted = false;
        OBSSourceAutoRelease source;
        OBSVolMeter meter;
        std::atomic<float> leftDb{-60.0f};
        std::atomic<float> rightDb{-60.0f};
    };

    static void onMeter(void *data, const float magnitude[], const float peak[], const float inputPeak[]);
    void report(const Strip &strip) const;
    void reportMaster() const;
    std::unique_ptr<Strip> createStrip(int index, const AudioChannel &channel, uint32_t outputChannel);
    void apply(Strip &strip) const;
    void applyAll();

    LevelsCallback m_onLevels;
    std::vector<std::unique_ptr<Strip>> m_strips; // só canais com fonte
    int m_masterIndex = -1;
    double m_masterDb = 0.0;
    bool m_masterMuted = false;
};

} // namespace take
