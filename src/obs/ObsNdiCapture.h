#pragma once

#include "NdiReceiver.h"
#include "NdiSource.h"

#include <obs.h>

#include <atomic>
#include <memory>
#include <thread>

namespace take {

// O que roda dentro de uma fonte `take_ndi_source` (ObsNdiSource): um NdiReceiver e a thread que
// chama capture() e entrega cada quadro à libobs (vídeo assíncrono e som). Vídeo UYVY (709 a
// partir de 720 linhas, 601 abaixo, faixa limitada) ou BGRA/BGRX (faixa cheia); som planar em
// float, mono ou estéreo (com mais canais, só os dois primeiros), só com "Receber o áudio da
// fonte". Os quadros levam a hora da chegada (a fonte é sem buffer, como as câmeras do Take).
//
// O tally pedido (setTally, qualquer thread) é aplicado pela própria thread de captura, então o
// NDI só é chamado de uma thread. Ao destruir: para a thread, junta, e só então solta o receiver.
class ObsNdiCapture final : public NdiFrameSink
{
public:
    // Quanto cada capture() espera por um quadro: também o tempo máximo para a thread parar.
    static constexpr std::uint32_t CaptureTimeoutMs = 100;

    ObsNdiCapture(obs_source_t *source, const ndi::NdiApi &api, const NdiSource &settings);
    ~ObsNdiCapture() override;

    ObsNdiCapture(const ObsNdiCapture &) = delete;
    ObsNdiCapture &operator=(const ObsNdiCapture &) = delete;

    // Sem efeito se o input desligou "Enviar tally para a câmera".
    void setTally(const ndi::Tally &tally);

    void receiveVideo(const ndi::VideoFrameV2 &frame) override;
    void receiveAudio(const ndi::AudioFrameV3 &frame) override;

private:
    enum TallyBit : int { TallyProgram = 1, TallyPreview = 2 };

    void run();
    void applyTally();

    obs_source_t *m_source; // dono dela é a libobs: esta captura vive dentro da fonte
    const bool m_receiveAudio;
    const bool m_sendsTally;
    std::unique_ptr<NdiReceiver> m_receiver;
    std::atomic<int> m_wantedTally{0};
    int m_sentTally = 0; // só a thread de captura lê e escreve
    std::atomic<bool> m_stopping{false};
    std::thread m_thread; // por último: começa com o resto pronto
};

} // namespace take
