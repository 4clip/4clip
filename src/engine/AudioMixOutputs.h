#pragma once

#include "AudioMixes.h"
#include "AudioSinkPort.h"

#include <QList>

#include <functional>
#include <memory>
#include <vector>

namespace take {

class AudioRing;

// Uma captura das amostras de uma mixagem do motor, enquanto o objeto existir. Na libobs,
// ObsAudioTap (raw audio callback); ao destruir, ninguém mais escreve no anel.
class AudioTap
{
public:
    virtual ~AudioTap() = default;
};

// As mixagens que tocam em dispositivos (bus com saída física, fones): para cada rota, um anel,
// uma captura da mixagem escrevendo nele e uma porta de saída lendo dele. Sem libobs: o motor
// injeta como capturar (TapFactory) e como tocar (AudioSinkFactory); nos testes, falsos.
class AudioMixOutputs
{
public:
    using TapFactory = std::function<std::unique_ptr<AudioTap>(int mix, AudioRing &ring)>;

    // Anel de ~85 ms a 48 kHz: mais que o buffer da placa, pouco o bastante para o retorno.
    static constexpr int RingFrames = 4096;

    AudioMixOutputs(AudioSinkFactory sinks, TapFactory taps, int sampleRate);
    ~AudioMixOutputs();
    AudioMixOutputs(const AudioMixOutputs &) = delete;
    AudioMixOutputs &operator=(const AudioMixOutputs &) = delete;

    // Troca a lista toda. Rota que continua não é fechada (o som não corta); rota nova abre.
    void apply(const QList<AudioOutputRoute> &routes);
    // Fecha e abre de novo as saídas nestes dispositivos (voltou, caiu, foi escolhido de novo).
    // As outras continuam tocando sem corte.
    void reopen(const QStringList &devices);
    QList<AudioOutputRoute> routes() const;
    // As rotas cujo dispositivo está tocando agora.
    QList<AudioOutputRoute> playing() const;
    // As que deviam tocar e não tocam: não abriram ou caíram depois (erro da placa).
    QList<AudioOutputRoute> silent() const;

private:
    // A ordem dos membros importa: a captura sai antes da porta, e as duas antes do anel.
    struct Output
    {
        AudioOutputRoute route;
        std::unique_ptr<AudioRing> ring;
        std::unique_ptr<AudioSinkPort> sink;
        std::unique_ptr<AudioTap> tap;
    };

    std::unique_ptr<Output> create(const AudioOutputRoute &route) const;
    void open(Output &output) const;

    AudioSinkFactory m_sinks;
    TapFactory m_taps;
    int m_sampleRate;
    std::vector<std::unique_ptr<Output>> m_outputs;
};

} // namespace take
