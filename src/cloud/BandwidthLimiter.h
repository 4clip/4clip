#pragma once

#include <QtGlobal>

#include <functional>

namespace fourclip {

// Limite de banda do envio (token bucket). O balde enche `bytesPerSecond` por segundo, até
// um segundo de folga. Um pedaço maior que a folga deixa o saldo negativo: quem pede espera
// até o saldo voltar a zero, então a média nunca passa do limite e nada bloqueia (quem chama
// agenda o envio para depois da espera). 0 = sem limite.
class BandwidthLimiter
{
public:
    using MonotonicClock = std::function<qint64()>; // milissegundos que só andam para a frente

    explicit BandwidthLimiter(MonotonicClock clock);

    qint64 bytesPerSecond() const { return m_rate; }
    // Trocar o limite recomeça com o balde cheio.
    void setBytesPerSecond(qint64 rate);
    // Reserva `bytes` e diz quantos milissegundos esperar antes de enviá-los.
    qint64 reserve(qint64 bytes);

private:
    void refill();

    MonotonicClock m_clock;
    qint64 m_rate = 0;
    double m_tokens = 0.0;
    qint64 m_lastMs = 0;
};

} // namespace fourclip
