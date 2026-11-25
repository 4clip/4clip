#include "PeakLimiter.h"

#include <algorithm>
#include <cmath>

namespace fourclip {

namespace {

constexpr double MillisecondsPerSecond = 1000.0;

double dbToLinear(double db)
{
    return std::pow(10.0, db / 20.0);
}

float finite(float sample)
{
    return std::isfinite(sample) ? sample : 0.0f;
}

} // namespace

PeakLimiter::SlidingMinimum::SlidingMinimum(int window)
    : m_entries(std::size_t(window) + 1)
    , m_window(window)
{
}

double PeakLimiter::SlidingMinimum::push(double value)
{
    const std::size_t capacity = m_entries.size();
    // Tira do fim quem é maior ou igual: nunca mais será o mínimo.
    while (m_size > 0 && m_entries[(m_head + m_size - 1) % capacity].value >= value)
        --m_size;
    m_entries[(m_head + m_size) % capacity] = {m_index, value};
    ++m_size;
    // Tira do começo quem saiu da janela.
    while (m_entries[m_head].index <= m_index - m_window) {
        m_head = (m_head + 1) % capacity;
        --m_size;
    }
    ++m_index;
    return m_entries[m_head].value;
}

void PeakLimiter::SlidingMinimum::reset()
{
    m_head = 0;
    m_size = 0;
    m_index = 0;
}

PeakLimiter::PeakLimiter(int sampleRate)
    : m_lookahead(std::max(1, int(std::lround(sampleRate * LookaheadMs / MillisecondsPerSecond))))
    , m_releaseCoefficient(std::exp(-MillisecondsPerSecond / (ReleaseMs * std::max(1, sampleRate))))
    , m_ceiling(dbToLinear(DefaultCeilingDb))
    , m_mixStep(1.0 / double(m_lookahead))
    , m_minimum(m_lookahead + 1)
    , m_average(std::size_t(m_lookahead), 1.0)
    , m_delayLeft(std::size_t(m_lookahead), 0.0f)
    , m_delayRight(std::size_t(m_lookahead), 0.0f)
{
    reset();
}

void PeakLimiter::setCeilingDb(double db)
{
    const double bounded = std::isfinite(db) ? std::clamp(db, MinCeilingDb, MaxCeilingDb) : DefaultCeilingDb;
    if (bounded == m_ceilingDb)
        return;
    m_ceilingDb = bounded;
    m_ceiling = dbToLinear(bounded);
}

void PeakLimiter::reset()
{
    m_minimum.reset();
    m_envelope = 1.0;
    std::fill(m_average.begin(), m_average.end(), 1.0);
    m_averageSum = double(m_lookahead);
    m_averagePos = 0;
    m_gain = 1.0;
    m_mix = m_enabled ? 1.0 : 0.0;
    std::fill(m_delayLeft.begin(), m_delayLeft.end(), 0.0f);
    std::fill(m_delayRight.begin(), m_delayRight.end(), 0.0f);
    m_delayPos = 0;
}

// Calculado mesmo desligado: ao ligar, as amostras já na linha de atraso têm o ganho certo.
double PeakLimiter::requestedGain(float left, float right) const
{
    const double peak = std::max(std::fabs(double(left)), std::fabs(double(right)));
    if (peak <= m_ceiling)
        return 1.0;
    return m_ceiling / peak;
}

// Mínimo da janela (antecipação), ataque imediato e liberação exponencial, e a média móvel das
// últimas m_lookahead amostras: a amostra que sai da linha de atraso nunca recebe ganho maior que
// o que ela pediu, e a descida é uma rampa (sem degrau).
double PeakLimiter::smoothedGain(double requested)
{
    const double held = m_minimum.push(requested);
    m_envelope = held < m_envelope ? held : held - (held - m_envelope) * m_releaseCoefficient;
    m_averageSum += m_envelope - m_average[m_averagePos];
    m_average[m_averagePos] = m_envelope;
    m_averagePos = (m_averagePos + 1) % m_average.size();
    return std::min(1.0, m_averageSum / double(m_lookahead));
}

// Mistura o ganho do limiter com 1 conforme a rampa de ligar/desligar.
double PeakLimiter::appliedGain(double limiterGain)
{
    const double target = m_enabled ? 1.0 : 0.0;
    m_mix = m_mix < target ? std::min(target, m_mix + m_mixStep) : std::max(target, m_mix - m_mixStep);
    return 1.0 - m_mix + m_mix * limiterGain;
}

// Troca a amostra que entra pela que entrou m_lookahead amostras antes.
void PeakLimiter::delay(float &left, float &right)
{
    std::swap(left, m_delayLeft[m_delayPos]);
    std::swap(right, m_delayRight[m_delayPos]);
    m_delayPos = (m_delayPos + 1) % m_delayLeft.size();
}

void PeakLimiter::process(float *left, float *right, int frames)
{
    if (!left || !right)
        return;
    const auto ceiling = float(m_ceiling);
    for (int i = 0; i < frames; ++i) {
        float l = finite(left[i]);
        float r = finite(right[i]);
        m_gain = appliedGain(smoothedGain(requestedGain(l, r)));
        delay(l, r);
        l = float(l * m_gain);
        r = float(r * m_gain);
        if (m_mix >= 1.0) { // arredondamento do float: o teto é garantido
            l = std::clamp(l, -ceiling, ceiling);
            r = std::clamp(r, -ceiling, ceiling);
        }
        left[i] = l;
        right[i] = r;
    }
}

double PeakLimiter::gainReductionDb() const
{
    return 20.0 * std::log10(std::max(m_gain, 1e-6));
}

} // namespace fourclip
