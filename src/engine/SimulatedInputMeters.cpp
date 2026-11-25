#include "SimulatedInputMeters.h"

#include <QRandomGenerator>

#include <utility>

namespace fourclip {

namespace {

// Passeio aleatório suave entre -36 e -4 dBFS, como fala ou música (igual aos canais).
constexpr double QuietDb = -36.0;
constexpr double LoudDb = -4.0;
constexpr double Smoothing = 0.35;

double step(double current)
{
    const double target = QuietDb + QRandomGenerator::global()->generateDouble() * (LoudDb - QuietDb);
    return current + (target - current) * Smoothing;
}

} // namespace

void SimulatedInputMeters::track(const Input &input)
{
    m_hasAudio.insert(input.id, InputKind::hasAudio(input.kind));
}

void SimulatedInputMeters::forget(InputId input)
{
    m_hasAudio.remove(input);
    m_levels.remove(input);
}

void SimulatedInputMeters::clear()
{
    m_hasAudio.clear();
    m_levels.clear();
}

void SimulatedInputMeters::setInputs(const QList<InputId> &inputs)
{
    m_requested = inputs;
}

QList<InputAudioLevel> SimulatedInputMeters::tick()
{
    QList<InputAudioLevel> levels;
    for (InputId input : std::as_const(m_requested)) {
        if (m_hasAudio.contains(input))
            levels.append(next(input));
    }
    return levels;
}

InputAudioLevel SimulatedInputMeters::next(InputId input)
{
    InputAudioLevel level;
    level.input = input;
    if (!m_hasAudio.value(input))
        return level;
    Level &current = m_levels[input];
    current.left = step(current.left);
    current.right = step(current.right);
    level.leftDb = current.left;
    level.rightDb = current.right;
    level.hasAudio = true;
    return level;
}

} // namespace fourclip
