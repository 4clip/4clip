#pragma once

#include "AudioMixes.h"
#include "NewInputAudio.h"
#include "PeakLimiter.h"

#include <QList>
#include <QString>
#include <QVariantMap>

#include <array>
#include <optional>

namespace fourclip {

// Configurações › Áudio. Fica no preset e vai inteira ao motor; os padrões de novos inputs
// (newInputs) viajam junto, mas só valem ao criar um input (InputsController::newDraft).
struct AudioSettings
{
    static constexpr int MinSyncOffsetMs = 0;
    static constexpr int MaxSyncOffsetMs = 500;
    static constexpr int MinReferenceDb = -24;
    static constexpr int MaxReferenceDb = -12;
    static constexpr int DefaultReferenceDb = -18; // padrão de broadcast
    static constexpr double MinLimiterCeilingDb = PeakLimiter::MinCeilingDb;
    static constexpr double MaxLimiterCeilingDb = PeakLimiter::MaxCeilingDb;
    static constexpr double DefaultLimiterCeilingDb = PeakLimiter::DefaultCeilingDb;
    static constexpr double LimiterCeilingStepDb = 0.5;

    // Dispositivo de saída onde a técnica ouve os canais do mixer (id do sistema).
    // Vazio: nenhum (o som só vai para a transmissão e a gravação).
    QString monitorDevice;
    // Atraso dos canais do mixer (mesa, microfone) para alinhar com o vídeo das câmeras.
    int syncOffsetMs = 0;
    // Canais do mixer somados em mono (a mesa manda só um lado do estéreo).
    bool mono = false;
    // Nível alvo: os medidores ficam amarelos acima dele.
    int referenceDb = DefaultReferenceDb;
    // Limiter de pico no Master do 4clip (ObsMasterBus), antes da transmissão, da gravação e do
    // loudness. Teto em dBFS, de MinLimiterCeilingDb a MaxLimiterCeilingDb em passos de 0,5.
    bool limiter = false;
    double limiterCeilingDb = DefaultLimiterCeilingDb;
    // Buses auxiliares A–E (mixagens 1–5 da libobs), nesta ordem.
    std::array<AudioBus, AudioMixes::BusCount> buses;
    // Saída dos fones: o dispositivo (vazio: sem fones) e qual mixagem ouvir (Master ou um bus).
    QString headphonesDevice;
    int headphonesMix = AudioMixes::Master;
    // Padrões dos inputs novos: o motor os ignora, e mudar só eles não reaplica o mixer.
    NewInputAudio newInputs;

    bool operator==(const AudioSettings &) const = default;
    // Igual em tudo o que o motor usa (todos os campos menos newInputs).
    bool sameForEngine(const AudioSettings &other) const;

    // Valores fora da faixa voltam para dentro dela. Fones numa mixagem que não está
    // disponível (bus desligado) voltam ao Master: fones calados com a tela dizendo outra
    // coisa enganam a técnica.
    AudioSettings clamped() const;

    // Bus da mixagem `mix` (1–5). Sem verificação: use AudioMixes::isBus antes.
    const AudioBus &bus(int mix) const { return buses[std::size_t(mix - AudioMixes::FirstBus)]; }
    AudioBus &bus(int mix) { return buses[std::size_t(mix - AudioMixes::FirstBus)]; }
    // O Master sempre; um bus só se estiver ativo.
    bool mixAvailable(int mix) const;
    // A mixagem que vale de fato para uma saída (transmissão, gravação, fones): `mix` se está
    // disponível; senão (bus desligado, valor inválido) o Master.
    int effectiveMix(int mix) const;
    // Bits das mixagens que podem receber canais: o Master e os buses ativos.
    AudioMixes::Mask availableMixes() const;
    // O que toca em dispositivos: cada bus ativo com saída física e os fones (se a mixagem
    // escolhida para eles estiver disponível). Na ordem dos buses, os fones por último.
    QList<AudioOutputRoute> outputRoutes() const;
    // A rota que recebe o "Solo nos fones" de um input: a dos fones, quando eles tocam. Se ela
    // coincide com a de um bus (mesmo dispositivo e mixagem), é a mesma saída física e o solo
    // toca nela também. Sem fones (ou na mixagem de um bus desligado): nenhuma.
    std::optional<AudioOutputRoute> soloRoute() const;
    // Onde a libobs monitora de fato. Vazio quando os fones usam o mesmo dispositivo: os dois
    // juntos tocariam os canais duas vezes, com atrasos diferentes (eco). Os fones ganham.
    QString monitoringDevice() const;
    bool monitorSharesHeadphones() const;
    // Dispositivos que estas configurações usam: monitoramento, saídas dos buses ativos e fones.
    QStringList usedDevices() const;

    // Chaves: monitorDevice, syncOffsetMs, mono, referenceDb, limiter, limiterCeilingDb, buses
    // [{name, active, outputDevice}], headphonesDevice, headphonesMix, newInputsFollowVideo,
    // muteNewCameras. Sem buses (preset antigo): todos desligados. Sem os padrões de novos inputs
    // nem o limiter: os da struct (limiter desligado, teto em -1 dBFS; o som não muda).
    QVariantMap toMap() const;
    static AudioSettings fromMap(const QVariantMap &map);
};

} // namespace fourclip
