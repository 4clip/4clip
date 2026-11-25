#pragma once

#include "NdiReceiver.h"
#include "NdiSource.h"

#include <obs.h>

#include <atomic>
#include <memory>
#include <thread>

namespace fourclip {

// O que roda dentro de uma fonte `fourclip_ndi_source` (ObsNdiSource): um NdiReceiver e a thread que
// chama capture() e entrega cada quadro à libobs (vídeo assíncrono e som). Vídeo UYVY (709 a
// partir de 720 linhas, 601 abaixo, faixa limitada) ou BGRA/BGRX (faixa cheia); som planar em
// float, mono ou estéreo (com mais canais, só os dois primeiros), só com "Receber o áudio da
// fonte". Os quadros levam a hora da chegada (a fonte é sem buffer, como as câmeras do 4clip).
//
// Fonte que para de mandar vídeo (câmera desligada, rede caiu) não fica congelada no último
// quadro: depois de StaleVideoMs sem vídeo, a imagem é limpa e aparece o fundo preto do input
// (como o Stream com clear_on_media_end), antes de o sinal virar "perdido".
//
// O tally pedido (setTally, qualquer thread) é aplicado pela própria thread de captura, então o
// NDI só é chamado de uma thread. Ao destruir: para a thread, junta, e só então solta o receiver.
class ObsNdiCapture final : public NdiFrameSink
{
public:
    // Quanto cada capture() espera por um quadro: também o tempo máximo para a thread parar (e
    // para recriar a fonte segurar a thread do Qt). Cerca de um quadro: o capture volta assim que
    // chega vídeo ou som, então não muda a latência.
    static constexpr std::uint32_t CaptureTimeoutMs = 33;
    // Sem vídeo por este tempo, a imagem é limpa (abaixo dos 3 s do sinal "perdido").
    static constexpr std::uint64_t StaleVideoMs = 1000;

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
    void clearIfStale();

    obs_source_t *m_source; // dono dela é a libobs: esta captura vive dentro da fonte
    const bool m_receiveAudio;
    const bool m_sendsTally;
    std::unique_ptr<NdiReceiver> m_receiver;
    std::atomic<int> m_wantedTally{0};
    int m_sentTally = 0; // só a thread de captura lê e escreve
    std::uint64_t m_lastVideoNs = 0; // idem; 0 = nenhum quadro na tela
    std::atomic<bool> m_stopping{false};
    std::thread m_thread; // por último: começa com o resto pronto
};

} // namespace fourclip
