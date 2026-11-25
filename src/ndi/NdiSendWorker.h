#pragma once

#include "NdiBufferSlots.h"
#include "NdiFrames.h"

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

namespace fourclip {

class NdiSender;

// A ponte entre as threads da libobs e o NDI de uma saída. pushVideo e pushAudio rodam nos
// callbacks da libobs (thread de vídeo e de áudio): só copiam para um buffer pré-alocado e
// acordam a thread própria do worker, que chama o NDI. Nunca esperam e nunca alocam: sem buffer
// livre, o quadro ou o bloco é descartado e contado. A trava só protege os índices das filas
// (a cópia fica fora dela). O envio é síncrono (send_video_v2), então o buffer volta à fila
// livre assim que o NDI devolve.
//
// Dono do NdiSender: stop() junta a thread e destrói o sender (a fonte some da rede).
class NdiSendWorker
{
public:
    static constexpr int VideoBuffers = 3;
    static constexpr int AudioBlocks = 32;
    static constexpr int AudioBlockFrames = 1024; // AUDIO_OUTPUT_FRAMES da libobs

    explicit NdiSendWorker(std::unique_ptr<NdiSender> sender);
    ~NdiSendWorker();

    NdiSendWorker(const NdiSendWorker &) = delete;
    NdiSendWorker &operator=(const NdiSendWorker &) = delete;

    // Aloca os buffers do vídeo e descarta o que estava na fila. Só com nenhum callback ligado
    // (antes de ligar o vídeo ou depois de desligar): espera o envio em curso terminar.
    void configureVideo(const NdiVideoFormat &format);
    // Mesma regra, para o áudio (taxa do motor; sempre estéreo).
    void configureAudio(int sampleRate);
    void start();
    void stop();
    bool running() const { return m_thread.joinable(); }

    // Qualquer thread. false = descartado (sem buffer livre, ou fora do formato configurado).
    bool pushVideo(const NdiVideoPicture &picture);
    bool pushAudio(const NdiAudioBlock &block);

    std::uint64_t droppedVideo() const { return m_droppedVideo.load(std::memory_order_relaxed); }
    std::uint64_t droppedAudio() const { return m_droppedAudio.load(std::memory_order_relaxed); }
    // nullptr depois de stop().
    const NdiSender *sender() const { return m_sender.get(); }
    NdiVideoFormat videoFormat() const { return m_video; }

private:
    void run();
    void sendNext(std::unique_lock<std::mutex> &lock);
    void sendVideo(int slot);
    void sendAudio(int slot);
    void copyPicture(int slot, const NdiVideoPicture &picture);
    void copyBlock(int slot, const NdiAudioBlock &block);
    bool fitsVideo(const NdiVideoPicture &picture) const;
    float *blockData(int slot);
    void finishPush(NdiBufferSlots &queue, int slot);
    static bool drop(std::atomic<std::uint64_t> &counter);

    std::unique_ptr<NdiSender> m_sender;
    NdiVideoFormat m_video;
    int m_sampleRate = 0;

    std::vector<std::vector<std::uint8_t>> m_frames; // VideoBuffers quadros do tamanho do formato
    std::vector<std::int64_t> m_frameTimes;
    NdiBufferSlots m_videoSlots{VideoBuffers};

    std::vector<float> m_blocks; // AudioBlocks × canais × AudioBlockFrames, planar por bloco
    std::vector<int> m_blockFrames;
    std::vector<std::int64_t> m_blockTimes;
    NdiBufferSlots m_audioSlots{AudioBlocks};

    std::mutex m_mutex;
    std::condition_variable m_wake; // algo pronto para enviar, ou parar
    std::condition_variable m_idle; // um envio terminou
    bool m_stopping = false;
    std::thread m_thread;
    std::atomic<std::uint64_t> m_droppedVideo{0};
    std::atomic<std::uint64_t> m_droppedAudio{0};
};

} // namespace fourclip
