#pragma once

#include <QtGlobal>

namespace fourclip {

class AudioRing;

// O lado da placa de um AudioRing: entrega sempre o bloco inteiro e segura o nível do anel
// perto de um alvo. O motor escreve pelo relógio do computador e a placa (USB, por exemplo)
// lê pelo dela; a diferença, de dezenas a centenas de ppm, enche ou esvazia o anel aos poucos.
// Quando o nível médio sai da faixa, um bloco consome um quadro a mais ou a menos, esticado
// por interpolação linear (inaudível), em vez de cortar áudio ou tocar silêncio.
// Roda na thread da placa: nunca bloqueia nem aloca.
class AudioRingReader
{
public:
    // Média do nível: ~37 ms a 48 kHz com blocos da placa de até 512 quadros (com blocos
    // maiores o alvo sobe, veja targetFor). O nível oscila em volta da média; no fundo da faixa
    // (alvo - tolerância) o vale ainda guarda mais que um bloco; no topo, uma escrita cabe.
    static constexpr int TargetFrames = 1792;
    static constexpr int ToleranceFrames = 256;

    explicit AudioRingReader(AudioRing &ring, int targetFrames = TargetFrames);

    // Preenche `frames` quadros intercalados (L R...). Antes de juntar o alvo, e quando o anel
    // esvazia (o motor parou), toca silêncio e espera juntar de novo.
    void read(float *interleaved, int frames);

    quint64 underruns() const { return m_underruns; }
    quint64 adjustments() const { return m_adjustments; }

private:
    int targetFor(int frames) const;
    bool primed(int available, int frames);
    void readUnderrun(float *interleaved, int frames, int available);
    int sourceFrames(int frames, int available, int target);
    void stretch(float *interleaved, int frames, int consume);

    AudioRing &m_ring;
    const int m_target;
    bool m_primed = false;
    double m_level = 0.0; // média do nível do anel (amortece o dente de serra dos ticks)
    quint64 m_underruns = 0;
    quint64 m_adjustments = 0;
};

} // namespace fourclip
