#include "ProgramLoudness.h"

#include <cmath>
#include <limits>

namespace fourclip {

namespace {

constexpr double DisplaySteps = 10.0; // uma casa decimal
constexpr double Silence = -std::numeric_limits<double>::infinity();

} // namespace

ProgramLoudness::ProgramLoudness(Engine *engine, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_shortTerm(Silence)
    , m_momentary(Silence)
{
    Q_ASSERT(m_engine);
    connect(m_engine, &Engine::programLoudness, this, &ProgramLoudness::apply);
}

ProgramLoudness::Range ProgramLoudness::rangeOf(double lufs)
{
    if (!(lufs > SilenceLufs))
        return Range::Silent;
    if (lufs < LowBelowLufs)
        return Range::Low;
    if (lufs > HighAboveLufs)
        return Range::High;
    return Range::Good;
}

void ProgramLoudness::apply(double momentaryLufs, double shortTermLufs)
{
    const double momentary = displayValue(momentaryLufs);
    const double shortTerm = displayValue(shortTermLufs);
    if (momentary == m_momentary && shortTerm == m_shortTerm)
        return;

    m_momentary = momentary;
    m_shortTerm = shortTerm;
    emit changed();
}

// Silêncio (ou NaN) vira -inf para que dois silêncios seguidos sejam iguais.
double ProgramLoudness::displayValue(double lufs)
{
    if (!(lufs > SilenceLufs))
        return Silence;
    return std::round(lufs * DisplaySteps) / DisplaySteps;
}

} // namespace fourclip
