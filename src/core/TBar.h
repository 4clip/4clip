#pragma once

namespace fourclip {

// T-bar (transição manual), como numa mesa de corte: a barra fica onde a última transição
// manual terminou, e a próxima vai no sentido contrário (sem pular de volta). "Alça" é a
// posição desenhada: 0 = topo, 1 = base. "Posição" é o andamento da transição: 0 a 1.
class TBar
{
public:
    // Soltar perto do fim completa; perto do começo cancela; no meio, a mistura fica.
    static constexpr double CompleteAt = 0.9;
    static constexpr double CancelAt = 0.1;
    enum class Release { Complete, Cancel, Hold };

    double positionFor(double handle) const;
    double handleFor(double position) const;
    // Onde a alça descansa sem transição manual.
    double restingHandle() const { return m_atBottom ? 1.0 : 0.0; }
    bool atBottom() const { return m_atBottom; }

    static Release release(double position);
    // Uma transição manual chegou ao fim: a barra passa a descansar do outro lado.
    void flip() { m_atBottom = !m_atBottom; }

private:
    bool m_atBottom = false;
};

} // namespace fourclip
