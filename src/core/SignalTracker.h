#pragma once

#include "InputSignal.h"

#include <QtGlobal>

namespace fourclip {

// Estado do sinal de um stream a partir de leituras periódicas de um contador de quadros (vídeo
// ou áudio) que chegaram da rede. Sem quadro nenhum ainda: Connecting; quadro novo: Live; nenhum
// quadro novo por `LostAfterMs` depois de ter tido: Lost. Domínio puro: o motor lê o contador e o
// relógio e passa aqui (testado sem a libobs).
class SignalTracker
{
public:
    static constexpr qint64 LostAfterMs = 3000;

    // `frames`: total recebido pela fonte até agora; um total menor que o anterior é uma fonte
    // nova (refeita), que volta a Connecting. Devolve o estado depois da leitura.
    InputSignal::Value observe(quint64 frames, qint64 nowMs);
    InputSignal::Value state() const { return m_state; }

private:
    quint64 m_frames = 0;
    qint64 m_lastFrameMs = 0;
    bool m_hadFrames = false;
    InputSignal::Value m_state = InputSignal::Connecting;
};

} // namespace fourclip
