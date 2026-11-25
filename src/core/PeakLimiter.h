#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace fourclip {

// Limiter de pico estéreo do Master do 4clip (ObsMasterBus): nenhuma amostra sai acima do teto.
// O mesmo ganho vale para os dois lados (a imagem estéreo não anda). Antecipação de LookaheadMs:
// o som passa por uma linha de atraso e o ganho começa a descer antes do pico chegar; depois
// volta a 0 dB com liberação exponencial de ReleaseMs.
//
// A linha de atraso e a análise ficam sempre no caminho, mesmo desligado: ligar e desligar só
// passa de um ganho ao outro numa rampa de lookaheadFrames(), sem estalo nem pulo de tempo. Domínio puro, sem Qt nem libobs; process não aloca
// nem trava. Não é thread-safe: use sempre da mesma thread (a do áudio).
class PeakLimiter
{
public:
    static constexpr double LookaheadMs = 2.0;
    static constexpr double ReleaseMs = 100.0;
    static constexpr double MinCeilingDb = -6.0;
    static constexpr double MaxCeilingDb = 0.0;
    static constexpr double DefaultCeilingDb = -1.0;

    explicit PeakLimiter(int sampleRate);

    // Fora da faixa fica no limite. Vale a partir da próxima amostra.
    void setCeilingDb(double db);
    double ceilingDb() const { return m_ceilingDb; }
    void setEnabled(bool on) { m_enabled = on; }
    bool enabled() const { return m_enabled; }

    // Processa no lugar. A saída é a entrada atrasada de lookaheadFrames(). NaN vira silêncio.
    void process(float *left, float *right, int frames);
    // Atenuação aplicada na última amostra (0 sem atenuação, negativo atenuando).
    double gainReductionDb() const;
    int lookaheadFrames() const { return m_lookahead; }
    void reset();

private:
    // Mínimo do ganho pedido nas últimas `window` amostras (fila monotônica pré-alocada).
    class SlidingMinimum
    {
    public:
        explicit SlidingMinimum(int window);
        double push(double value);
        void reset();

    private:
        struct Entry
        {
            std::int64_t index;
            double value;
        };
        std::vector<Entry> m_entries; // anel com capacidade window + 1
        int m_window;
        std::size_t m_head = 0;
        std::size_t m_size = 0;
        std::int64_t m_index = 0;
    };

    double requestedGain(float left, float right) const;
    double smoothedGain(double requested);
    double appliedGain(double limiterGain);
    void delay(float &left, float &right);

    int m_lookahead;
    double m_releaseCoefficient;
    double m_ceilingDb = DefaultCeilingDb;
    double m_ceiling;
    bool m_enabled = false;
    double m_mix = 0.0; // 0 desligado, 1 ligado; anda em rampa até m_enabled
    double m_mixStep;

    SlidingMinimum m_minimum;
    double m_envelope = 1.0;
    std::vector<double> m_average; // últimos m_lookahead valores do envelope (média móvel)
    double m_averageSum = 0.0;
    std::size_t m_averagePos = 0;
    double m_gain = 1.0;

    std::vector<float> m_delayLeft;
    std::vector<float> m_delayRight;
    std::size_t m_delayPos = 0;
};

} // namespace fourclip
