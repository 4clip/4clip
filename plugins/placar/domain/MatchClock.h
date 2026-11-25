#pragma once

#include <QtGlobal>

namespace fourclip::placar {

// Cronômetro do período, sem tempo próprio: quem chama passa `nowMs` (monotônico, um
// QElapsedTimer no app; número fixo nos testes). Conta o tempo decorrido no período, sempre a
// partir de 0; como isso aparece (progressivo acumulado, regressivo) é regra do Match.
class MatchClock
{
public:
    static MatchClock paused(qint64 elapsedMs);

    void start(qint64 nowMs); // nada se já corre
    void pause(qint64 nowMs); // nada se já está parado
    qint64 elapsed(qint64 nowMs) const;
    bool running() const { return m_running; }
    void set(qint64 elapsedMs, qint64 nowMs);   // ajuste manual; correndo, continua correndo
    void adjust(qint64 deltaMs, qint64 nowMs); // ±1 s, ±1 min; nunca abaixo de 0

private:
    qint64 m_elapsedMs = 0; // acumulado até o último start/set (parado: o tempo todo)
    qint64 m_startedAtMs = 0;
    bool m_running = false;
};

} // namespace fourclip::placar
