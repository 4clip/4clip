#pragma once

#include "AudioMixes.h"
#include "AudioSinkPort.h"
#include "InputId.h"

#include <QList>

#include <functional>
#include <memory>
#include <vector>

namespace fourclip {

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
// injeta como capturar (TapFactory), como capturar um input só (InputTapFactory, o "Solo nos
// fones") e como tocar (AudioSinkFactory); nos testes, falsos.
class AudioMixOutputs
{
public:
    using TapFactory = std::function<std::unique_ptr<AudioTap>(int mix, AudioRing &ring)>;
    // Captura o som de um input (pré-fader). Nulo: o input não tem fonte com som agora.
    using InputTapFactory = std::function<std::unique_ptr<AudioTap>(InputId input, AudioRing &ring)>;

    // Anel de ~85 ms a 48 kHz: mais que o buffer da placa, pouco o bastante para o retorno.
    static constexpr int RingFrames = 4096;

    AudioMixOutputs(AudioSinkFactory sinks, TapFactory taps, int sampleRate, InputTapFactory inputTaps = {});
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

    // Solo: a saída da rota `route` passa a tocar só o input (NoInput: volta à mixagem). Troca só
    // a captura, sem fechar a porta (o som não corta). Vale também para a rota se ela aparecer
    // depois. Um solo por vez: o anterior volta à mixagem dele.
    void setSolo(const AudioOutputRoute &route, InputId input);
    InputId soloInput() const { return m_solo.input; }
    // Solta a captura do input em solo (as fontes dele vão ser refeitas ou removidas) e a cria
    // de novo, já nas fontes novas. A rota fica em silêncio entre os dois.
    void suspendSolo();
    void resumeSolo();

private:
    // A ordem dos membros importa: a captura sai antes da porta, e as duas antes do anel.
    struct Output
    {
        AudioOutputRoute route;
        std::unique_ptr<AudioRing> ring;
        std::unique_ptr<AudioSinkPort> sink;
        std::unique_ptr<AudioTap> tap;
    };

    struct Solo
    {
        AudioOutputRoute route;
        InputId input = NoInput;

        bool operator==(const Solo &) const = default;
    };

    std::unique_ptr<Output> create(const AudioOutputRoute &route) const;
    void open(Output &output) const;
    Output *find(const AudioOutputRoute &route) const;
    // A captura certa para a rota: a do input em solo, ou a da mixagem.
    std::unique_ptr<AudioTap> makeTap(const AudioOutputRoute &route, AudioRing &ring) const;
    void retap(const AudioOutputRoute &route);

    AudioSinkFactory m_sinks;
    TapFactory m_taps;
    InputTapFactory m_inputTaps;
    int m_sampleRate;
    Solo m_solo;
    bool m_soloSuspended = false;
    std::vector<std::unique_ptr<Output>> m_outputs;
};

} // namespace fourclip
