#pragma once

#include "NdiAbi.h"

#include <QByteArray>
#include <QString>

#include <cstdint>
#include <memory>

namespace fourclip {

// Quem recebe os quadros de um NdiReceiver::capture. Os quadros só valem durante a chamada: o
// receiver os devolve ao NDI logo depois.
class NdiFrameSink
{
public:
    virtual ~NdiFrameSink() = default;
    virtual void receiveVideo(const ndi::VideoFrameV2 &frame) = 0;
    virtual void receiveAudio(const ndi::AudioFrameV3 &frame) = 0;
};

// Recepção de uma fonte NDI (RAII de NDIlib_recv_create_v3 / NDIlib_recv_destroy). Vídeo em UYVY
// (ou BGRA quando a fonte tem alfa), progressivo, com o nome "4clip" para quem envia. Não tem
// thread: quem chama capture() (ObsNdiCapture) decide em qual, sempre a mesma.
class NdiReceiver
{
public:
    // nullptr se o NDI recusar criar o receiver. `source` é o nome completo ("MÁQUINA (fonte)").
    static std::unique_ptr<NdiReceiver> create(const ndi::NdiApi &api, const QString &source,
                                               ndi::RecvBandwidth bandwidth);
    ~NdiReceiver();

    NdiReceiver(const NdiReceiver &) = delete;
    NdiReceiver &operator=(const NdiReceiver &) = delete;

    // Espera até `timeoutMs` por um quadro e o entrega a `sink` (vídeo ou áudio; metadados e
    // avisos de estado são só devolvidos). Sempre libera o que o NDI deu. Devolve o tipo do quadro.
    ndi::FrameType capture(std::uint32_t timeoutMs, NdiFrameSink &sink);
    // Luz da câmera (program e preview). O NDI guarda e reenvia ao reconectar.
    void setTally(const ndi::Tally &tally);

private:
    NdiReceiver(const ndi::NdiApi &api, QByteArray source);

    // Cópia da tabela (só ponteiros de função): a libobs destrói a fonte numa thread própria, que
    // pode rodar depois de o NdiRuntime soltar a dele (a biblioteca nunca é descarregada).
    ndi::NdiApi m_api;
    QByteArray m_source; // o NDI pode guardar os ponteiros: vivem enquanto o receiver viver
    QByteArray m_name;
    ndi::RecvInstance m_instance = nullptr;
};

} // namespace fourclip
