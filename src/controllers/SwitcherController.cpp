#include "SwitcherController.h"

#include "InputModel.h"
#include "Logging.h"


#include <algorithm>

namespace fourclip {

SwitcherController::SwitcherController(Engine *engine, const InputModel *inputs, TransitionsController *transitions,
                                       QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_inputs(inputs)
    , m_transitions(transitions)
{
    Q_ASSERT(engine);
    Q_ASSERT(inputs);
    Q_ASSERT(transitions);
    m_last = buttonChoice(0);

    connect(transitions, &TransitionsController::buttonsChanged, this, &SwitcherController::onButtonsChanged);
    connect(this, &SwitcherController::previewIdChanged, this, &SwitcherController::refreshQuickPlayTransition);
    connect(this, &SwitcherController::transitionsChanged, this, &SwitcherController::refreshQuickPlayTransition);
    // A transição própria do input em preview pode mudar nas propriedades dele (replace: roles vazio).
    connect(inputs, &InputModel::dataChanged, this,
            [this](const QModelIndex &, const QModelIndex &, const QList<int> &roles) {
                if (roles.isEmpty())
                    refreshQuickPlayTransition();
            });
    connect(inputs, &InputModel::modelReset, this, &SwitcherController::refreshQuickPlayTransition);
    refreshQuickPlayTransition();

    connect(engine, &Engine::transitionProgress, this, [this](double position) {
        // Na T-bar a posição vem do operador; o eco do motor é ignorado.
        if (m_transitioning && m_drive == Drive::Automatic)
            setPosition(position);
    });
    connect(engine, &Engine::transitionFallback, this, &SwitcherController::onEngineFallback);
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
        emit tbarHandleChanged(); // a alça volta para onde descansa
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
    begin({Transitions::kindName(TransitionKind::Cut), TransitionSpec::cut()}, Drive::Automatic);
}

void SwitcherController::quickPlay()
{
    begin(quickPlayChoice(), Drive::Automatic);
}

void SwitcherController::fade(int durationMs)
{
    const TransitionSpec spec = TransitionSpec::of(TransitionKind::Fade, durationMs);
    begin({Transitions::kindName(TransitionKind::Fade), spec}, Drive::Automatic);
}

void SwitcherController::runTransition(const QString &name)
{
    if (const auto index = m_transitions->indexNamed(name))
        begin(buttonChoice(*index), Drive::Automatic);
    else
        qCWarning(lcSwitcher) << "Transição desconhecida:" << name;
}

void SwitcherController::take(int inputId)
{
    // Com uma transição em andamento (inclusive a T-bar parada no meio) não leva outro input
    // ao ar: completar a da T-bar poria no ar o preview antigo, não o input pedido.
    if (m_transitioning || !m_inputs->contains(inputId))
        return;
    selectPreview(inputId);
    quickPlay();
}

void SwitcherController::cutDirect(int inputId)
{
    if (m_transitioning || m_programId == inputId || !m_inputs->contains(inputId))
        return;
    m_programId = inputId;
    m_engine->setProgramSource(inputId);
    // Antes de avisar o program: quem ouve programIdChanged lê a transição que o levou ao ar.
    setLast({Transitions::kindName(TransitionKind::Cut), TransitionSpec::cut()});
    m_lastAired = TransitionSpec::cut();
    emit programIdChanged();
}

void SwitcherController::moveTBar(double handle)
{
    // Uma transição já completou neste gesto: até soltar, a barra não começa outra de volta.
    if (m_tbarLatched)
        return;
    const bool atBottomBefore = m_tbar.atBottom();
    setTBar(m_tbar.positionFor(handle));
    // Chegou ao fim durante o arraste (a barra virou de lado): trava até soltar.
    m_tbarLatched = m_tbar.atBottom() != atBottomBefore;
}

void SwitcherController::releaseTBar()
{
    m_tbarLatched = false;
    if (!m_transitioning || m_drive != Drive::Manual)
        return;
    switch (TBar::release(m_transitionPosition)) {
    case TBar::Release::Complete: completeManual(); break;
    case TBar::Release::Cancel: cancelManual(); break;
    case TBar::Release::Hold: break;
    }
}

double SwitcherController::tbarHandle() const
{
    const bool manual = m_transitioning && m_drive == Drive::Manual;
    return manual ? m_tbar.handleFor(m_transitionPosition) : m_tbar.restingHandle();
}

void SwitcherController::setTBar(double position)
{
    position = std::clamp(position, 0.0, 1.0);

    if (!m_transitioning) {
        if (position <= 0.0)
            return;
        begin(tbarChoice(), Drive::Manual);
    }

    // Uma transição automática em andamento não é controlada pela T-bar.
    if (m_drive != Drive::Manual)
        return;

    m_engine->setTransitionPosition(m_active, position);
    setPosition(position);
    if (position >= 1.0)
        completeManual();
}

// A barra chegou (ou foi solta perto) do fim: o preview vai ao ar e a barra descansa ali.
void SwitcherController::completeManual()
{
    if (!m_transitioning || m_drive != Drive::Manual)
        return;
    if (m_transitionPosition < 1.0)
        m_engine->setTransitionPosition(m_active, 1.0);
    m_tbar.flip();
    finish();
}

// Voltou (ou foi solta perto) do começo: nada muda no ar, o preview continua no preview.
void SwitcherController::cancelManual()
{
    if (!m_transitioning || m_drive != Drive::Manual)
        return;
    if (m_transitionPosition > 0.0)
        m_engine->setTransitionPosition(m_active, 0.0);
    m_engine->setProgramSource(m_programId);
    m_transitioning = false;
    m_drive = Drive::Automatic;
    m_incomingId = NoInput;
    m_transitionPosition = 0.0;
    emit transitioningChanged();
    emit transitionPositionChanged();
    emit tbarHandleChanged();
}

void SwitcherController::toggleFadeToBlack()
{
    m_fadeToBlack = !m_fadeToBlack;
    m_engine->setFadeToBlack(m_fadeToBlack);
    emit fadeToBlackChanged();
}

SwitcherController::Choice SwitcherController::buttonChoice(int index) const
{
    return {m_transitions->nameAt(index), m_transitions->button(index), index};
}

// Como no vMix: a transição própria do input que vai entrar; senão, a padrão (o 1º botão).
SwitcherController::Choice SwitcherController::quickPlayChoice() const
{
    const Input *incoming = m_inputs->find(m_previewId);
    if (incoming && incoming->transition)
        return {Transitions::kindName(incoming->transition->kind), *incoming->transition};
    return buttonChoice(0);
}

// A última transição com duração, com a configuração atual do botão dela; depois de um Cut,
// a padrão.
SwitcherController::Choice SwitcherController::tbarChoice() const
{
    if (m_last.button != NoButton)
        return buttonChoice(m_last.button);
    if (m_last.spec.kind != TransitionKind::Cut)
        return m_last;
    return buttonChoice(0);
}

void SwitcherController::begin(const Choice &choice, Drive drive)
{
    // T-bar parada no meio: CUT, Quick Play ou outra transição completam a troca.
    if (m_transitioning && m_drive == Drive::Manual && drive == Drive::Automatic) {
        completeManual();
        return;
    }
    if (m_transitioning || m_previewId == NoInput)
        return;

    qCDebug(lcSwitcher) << "Transição" << choice.name << "de" << m_programId << "para" << m_previewId;

    m_incomingId = m_previewId;
    m_active = m_transitions->forAir(choice.spec);
    m_lastAired = m_active;
    m_drive = drive;
    m_transitioning = true;
    m_transitionPosition = 0.0;
    emit activeTransitionChanged();
    emit transitioningChanged();
    emit transitionPositionChanged();
    setLast(choice);

    if (drive == Drive::Automatic)
        m_engine->startTransition(m_active);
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
    emit tbarHandleChanged();
}

void SwitcherController::setPosition(double position)
{
    if (qFuzzyCompare(m_transitionPosition + 1.0, position + 1.0))
        return;
    m_transitionPosition = position;
    emit transitionPositionChanged();
    if (m_drive == Drive::Manual)
        emit tbarHandleChanged();
}

void SwitcherController::setLast(const Choice &choice)
{
    const bool renamed = m_last.name != choice.name;
    m_last = choice;
    if (renamed)
        emit lastTransitionChanged();
}

// O motor não conseguiu rodar o Stinger e fez um Fade com a mesma duração.
void SwitcherController::onEngineFallback()
{
    if (!m_transitioning || m_active.kind == TransitionKind::Fade)
        return;
    m_active = TransitionSpec::of(TransitionKind::Fade, m_active.durationMs);
    m_lastAired = m_active;
    emit activeTransitionChanged();
}

QVariantMap SwitcherController::activeTransition() const
{
    return {
        {QStringLiteral("kind"), Transitions::kindName(m_active.kind)},
        {QStringLiteral("wipeDirection"), Transitions::directionName(m_active.wipeDirection)},
    };
}

// Um botão mudou: a última transição que veio dele passa a ter o nome e a configuração novos.
void SwitcherController::onButtonsChanged()
{
    if (m_last.button != NoButton)
        setLast(buttonChoice(m_last.button));
    emit transitionsChanged();
}

void SwitcherController::refreshQuickPlayTransition()
{
    const Choice choice = quickPlayChoice();
    const QVariantMap shown{
        {QStringLiteral("name"), choice.name},
        {QStringLiteral("kind"), Transitions::kindName(choice.spec.kind)},
        {QStringLiteral("durationMs"), choice.spec.durationMs},
    };
    if (shown == m_quickPlayShown)
        return;
    m_quickPlayShown = shown;
    emit quickPlayTransitionChanged();
}

} // namespace fourclip
