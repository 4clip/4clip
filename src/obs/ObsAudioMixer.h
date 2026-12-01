#pragma once

#include "Engine.h"
#include "Project.h"

#include <QList>

#include <obs.hpp>

#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>

namespace fourclip {

// Canais do mixer na libobs: cada canal com dispositivo vira uma fonte de captura de
// áudio com medidor, achada pelo id do canal. O Master não tem fonte: o volume e o mudo dele
// são aplicados em todos os canais, e o medidor dele mostra o canal mais alto.
class ObsAudioMixer
{
public:
    // Níveis de um canal, em dBFS. Chamado por publishLevels, na thread do Qt.
    using LevelsCallback = std::function<void(AudioChannelId channel, double leftDb, double rightDb)>;

    explicit ObsAudioMixer(LevelsCallback onLevels);
    ~ObsAudioMixer();
    ObsAudioMixer(const ObsAudioMixer &) = delete;
    ObsAudioMixer &operator=(const ObsAudioMixer &) = delete;

    // Cria as fontes já com as configurações do projeto (monitoramento, atraso, mono).
    // Devolve os nomes dos canais cujo dispositivo não foi encontrado.
    QStringList load(const QList<AudioChannel> &channels, const AudioSettings &settings);
    void clear();

    // Canal novo, ou o mesmo canal refeito (nome ou aparelho mudou). Devolve false se a fonte
    // não pôde ser criada.
    bool add(const AudioChannel &channel);
    bool update(const AudioChannel &channel);
    void remove(AudioChannelId channel);

    void setVolume(AudioChannelId channel, double db);
    void setMuted(AudioChannelId channel, bool muted);
    // Mixagens do canal (AudioMixes: bit 0 = Master, 1–5 = buses A–E): obs_source_set_audio_mixers.
    void setMixes(AudioChannelId channel, uint32_t mixes);
    // Monitoramento, atraso e mono valem para todos os canais com fonte.
    // Uma saída de monitoramento que o computador não tem fica guardada, mas desligada.
    void setSettings(const AudioSettings &settings);
    // Recria o monitoramento se a saída dele é um destes dispositivos: pode ter voltado
    // (interface reconectada) ou caído.
    void reapplyMonitoring(const QStringList &devices);

    // Entrega os níveis medidos desde a última vez: um por canal que mediu e um do Master.
    // Chamar num timer da thread do Qt. O medidor da libobs dispara ~47 vezes por segundo por
    // canal; repassar cada um (e o Master a cada canal) enchia a fila da interface de eventos.
    void publishLevels() const;

    // Saídas de áudio do computador onde a libobs consegue monitorar.
    static QList<DeviceInfo> outputDevices();

private:
    struct Strip
    {
        ObsAudioMixer *owner = nullptr;
        AudioChannelId id = NoAudioChannel;
        uint32_t outputChannel = 0;
        double volumeDb = 0.0;
        // Lidos também na thread de áudio (medidor do Master).
        std::atomic<bool> muted{false};
        std::atomic<uint32_t> mixes{0};
        OBSSourceAutoRelease source;
        OBSVolMeter meter;
        std::atomic<float> leftDb{-60.0f};
        std::atomic<float> rightDb{-60.0f};
        mutable std::atomic<bool> measured{false}; // mediu desde o último publishLevels
    };

    static void onMeter(void *data, const float magnitude[], const float peak[], const float inputPeak[]);
    Strip *strip(AudioChannelId channel) const;
    uint32_t freeOutputChannel() const;
    static void release(Strip &strip);
    void reportMaster() const;
    std::unique_ptr<Strip> createStrip(const AudioChannel &channel, uint32_t outputChannel);
    void apply(Strip &strip) const;
    void applyAll();
    void applyMonitorDevice();
    static bool hasOutputDevice(const QString &id);

    LevelsCallback m_onLevels;
    std::vector<std::unique_ptr<Strip>> m_strips; // só canais com fonte
    // A lista muda na thread do Qt (canal novo ou removido) e é lida na de áudio (medidor do
    // Master). Nunca segurado ao soltar um medidor: a libobs chama onMeter com a trava dela.
    mutable std::mutex m_stripsLock;
    AudioChannelId m_masterId = NoAudioChannel;
    double m_masterDb = 0.0;
    AudioSettings m_settings;
    bool m_monitoring = false; // a saída escolhida existe e a libobs aceitou
    std::atomic<bool> m_masterMuted{false}; // lido também na thread de áudio
};

} // namespace fourclip
