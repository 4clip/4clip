#include "SwitcherController.h"

#include "InputModel.h"
#include "Logging.h"

#include <QVariantMap>

#include <algorithm>

namespace take {

SwitcherController::SwitcherController(Engine *engine, const InputModel *inputs, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_inputs(inputs)
    , m_transitions{
          {QStringLiteral("Fade"), TransitionKind::Fade, 500},
          {QStringLiteral("Merge"), TransitionKind::Merge, 1000},
          {QStringLiteral("Wipe"), TransitionKind::Wipe, 800},
          {QStringLiteral("Stinger"), TransitionKind::Stinger, 1200},
      }
    , m_lastTransition(m_transitions.constFirst().name)
{
    Q_ASSERT(engine);
    Q_ASSERT(inputs);

    connect(engine, &Engine::transitionProgress, this, [this](double position) {
        // Na T-bar a posição vem do operador; o eco do motor é ignorado.
        if (m_transitioning && m_drive == Drive::Automatic)
            setPosition(position);
    });
    connect(engine, &Engine::transitionFinished, this, [this] {
        // Na T-bar quem termina é o operador (setTBar chega a 1), não o motor.
        if (m_transitioning && m_drive == Drive::Automatic)
            finish();
    });
}

void SwitcherController::reset(InputId program, InputId preview)
{
    const bool wasTransitioning = m_transitioning;
    m_transitioning = false;
    m_drive = Drive::Automatic;
    m_incomingId = NoInput;
    m_transitionPosition = 0.0;
    m_programId = m_inputs->contains(program) ? program : NoInput;
    m_previewId = m_inputs->contains(preview) ? preview : NoInput;

    m_engine->setProgramSource(m_programId);
    m_engine->setPreviewSource(m_previewId);

    if (wasTransitioning) {
        emit transitioningChanged();
        emit transitionPositionChanged();
    }
    emit programIdChanged();
    emit previewIdChanged();
}

void SwitcherController::forgetInput(InputId input)
{
    const bool affected = m_programId == input || m_previewId == input || (m_transitioning && m_incomingId == input);
    if (!affected)
        return;
    reset(m_programId == input ? NoInput : m_programId, m_previewId == input ? NoInput : m_previewId);
}

void SwitcherController::selectPreview(int inputId)
{
    if (m_transitioning || m_previewId == inputId || !m_inputs->contains(inputId))
        return;
    m_previewId = inputId;
    m_engine->setPreviewSource(inputId);
    emit previewIdChanged();
}

void SwitcherController::cut()
{
    begin({QStringLiteral("Cut"), TransitionKind::Cut, 0}, Drive::Automatic);
}

void SwitcherController::quickPlay()
{
    // Como no vMix: Quick Play usa a transição padrão (a primeira da lista).
    begin(m_transitions.constFirst(), Drive::Automatic);
}

void SwitcherController::runTransition(const QString &name)
{
    if (const Transition *transition = transitionNamed(name))
        begin(*transition, Drive::Automatic);
    else
        qCWarning(lcSwitcher) << "Transição desconhecida:" << name;
}

void SwitcherController::cutDirect(int inputId)
{
    if (m_transitioning || m_programId == inputId || !m_inputs->contains(inputId))
        return;
    m_programId = inputId;
    m_engine->setProgramSource(inputId);
    emit programIdChanged();
    setLastTransition(QStringLiteral("Cut"));
}

void SwitcherController::setTBar(double position)
{
    position = std::clamp(position, 0.0, 1.0);

    if (!m_transitioning) {
        if (position <= 0.0)
            return;
        // A T-bar usa a última transição com duração; depois de um Cut, usa a padrão.
        const Transition *transition = transitionNamed(m_lastTransition);
        begin(transition ? *transition : m_transitions.constFirst(), Drive::Manual);
    }

    // Uma transição automática em andamento não é controlada pela T-bar.
    if (m_drive != Drive::Manual)
        return;

    m_engine->setTransitionPosition(m_activeKind, position);
    setPosition(position);
    if (position >= 1.0)
        finish();
}

void SwitcherController::toggleFadeToBlack()
{
    m_fadeToBlack = !m_fadeToBlack;
    m_engine->setFadeToBlack(m_fadeToBlack);
    emit fadeToBlackChanged();
}

QVariantList SwitcherController::transitionsForQml() const
{
    QVariantList result;
    result.reserve(m_transitions.size());
    for (const Transition &transition : m_transitions) {
        result.append(QVariantMap{
            {QStringLiteral("name"), transition.name},
            {QStringLiteral("durationMs"), transition.durationMs},
        });
    }
    return result;
}

const SwitcherController::Transition *SwitcherController::transitionNamed(const QString &name) const
{
    const auto it = std::find_if(m_transitions.cbegin(), m_transitions.cend(),
                                 [&name](const Transition &transition) { return transition.name == name; });
    return it != m_transitions.cend() ? &*it : nullptr;
}

void SwitcherController::begin(const Transition &transition, Drive drive)
{
    if (m_transitioning || m_previewId == NoInput)
        return;

    qCDebug(lcSwitcher) << "Transição" << transition.name << "de" << m_programId << "para" << m_previewId;

    m_incomingId = m_previewId;
    m_activeKind = transition.kind;
    m_drive = drive;
    m_transitioning = true;
    m_transitionPosition = 0.0;
    emit transitioningChanged();
    emit transitionPositionChanged();
    setLastTransition(transition.name);

    if (drive == Drive::Automatic)
        m_engine->startTransition(transition.kind, transition.durationMs);
}

void SwitcherController::finish()
{
    if (!m_transitioning)
        return;

    const InputId previousProgram = m_programId;
    m_programId = m_incomingId;
    m_previewId = previousProgram;
    m_engine->setProgramSource(m_programId);
    m_engine->setPreviewSource(m_previewId);

    m_transitioning = false;
    m_drive = Drive::Automatic;
    m_incomingId = NoInput;
    m_transitionPosition = 0.0;

    emit programIdChanged();
    emit previewIdChanged();
    emit transitioningChanged();
    emit transitionPositionChanged();
}

void SwitcherController::setPosition(double position)
{
    if (qFuzzyCompare(m_transitionPosition + 1.0, position + 1.0))
        return;
    m_transitionPosition = position;
    emit transitionPositionChanged();
}

void SwitcherController::setLastTransition(const QString &name)
{
    if (m_lastTransition == name)
        return;
    m_lastTransition = name;
    emit lastTransitionChanged();
}

} // namespace take
