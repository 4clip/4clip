#pragma once

namespace fourclip {

// Nível do preto do FTB ao longo do fade (0 = sem preto, 1 = tela toda preta), com a curva
// InOutQuad de antes. Quem anda o tempo é o relógio do vídeo (ObsBlackFade, no tick da libobs), não
// um timer da thread do Qt: uma travada da interface no meio do fade não aparece na transmissão.
// Apertar FTB no meio do caminho volta dali, sem pular. Lógica pura, sem libobs.
class BlackFade
{
public:
    static constexpr double DurationMs = 500.0;

    // Começa um fade novo do nível atual até `target` (0 ou 1).
    void fadeTo(double target);
    void advance(double elapsedMs);

    double level() const;
    bool settled() const { return m_elapsedMs >= DurationMs; }

private:
    double m_from = 0.0;
    double m_to = 0.0;
    double m_elapsedMs = DurationMs;
};

} // namespace fourclip
