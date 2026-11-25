#pragma once

#include "Engine.h"
#include "Project.h"

#include <QList>

#include <obs.hpp>

#include <atomic>
#include <functional>
#include <memory>
#include <vector>

namespace fourclip {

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

    // Cria as fontes já com as configurações do projeto (monitoramento, atraso, mono).
    // Devolve os nomes dos canais cujo dispositivo não foi encontrado.
    QStringList load(const QList<AudioChannel> &channels, const AudioSettings &settings);
    void clear();

    void setVolume(int channel, double db);
    void setMuted(int channel, bool muted);
    // Mixagens do canal (AudioMixes: bit 0 = Master, 1–5 = buses A–E): obs_source_set_audio_mixers.
    void setMixes(int channel, uint32_t mixes);
    // Monitoramento, atraso e mono valem para todos os canais com fonte.
    // Uma saída de monitoramento que o computador não tem fica guardada, mas desligada.
    void setSettings(const AudioSettings &settings);
    // Recria o monitoramento se a saída dele é um destes dispositivos: pode ter voltado
    // (interface reconectada) ou caído.
    void reapplyMonitoring(const QStringList &devices);

    // Saídas de áudio do computador onde a libobs consegue monitorar.
    static QList<DeviceInfo> outputDevices();

private:
    struct Strip
    {
        ObsAudioMixer *owner = nullptr;
        int index = 0;
        uint32_t outputChannel = 0;
        double volumeDb = 0.0;
        // Lidos também na thread de áudio (medidor do Master).
        std::atomic<bool> muted{false};
        std::atomic<uint32_t> mixes{0};
        OBSSourceAutoRelease source;
        OBSVolMeter meter;
        std::atomic<float> leftDb{-60.0f};
        std::atomic<float> rightDb{-60.0f};
    };

    static void onMeter(void *data, const float magnitude[], const float peak[], const float inputPeak[]);
    Strip *strip(int channel) const;
    void report(const Strip &strip) const;
    void reportMaster() const;
    std::unique_ptr<Strip> createStrip(int index, const AudioChannel &channel, uint32_t outputChannel);
    void apply(Strip &strip) const;
    void applyAll();
    void applyMonitorDevice();
    static bool hasOutputDevice(const QString &id);

    LevelsCallback m_onLevels;
    std::vector<std::unique_ptr<Strip>> m_strips; // só canais com fonte
    int m_masterIndex = -1;
    double m_masterDb = 0.0;
    AudioSettings m_settings;
    bool m_monitoring = false; // a saída escolhida existe e a libobs aceitou
    std::atomic<bool> m_masterMuted{false}; // lido também na thread de áudio
};

} // namespace fourclip
