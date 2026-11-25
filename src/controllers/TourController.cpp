#include "TourController.h"

#include "Logging.h"
#include "TourCameras.h"
#include "TourProgress.h"
#include "TourRehearsal.h"
#include "TrainingSession.h"

namespace fourclip {

TourController::TourController(Parts parts, QObject *parent)
    : QObject(parent)
    , m_training(parts.training)
    , m_progress(parts.progress)
    , m_cameras(parts.cameras)
{
    Q_ASSERT(parts.training && parts.progress && parts.cameras);
    connect(m_progress, &TourProgress::accomplished, this, &TourController::accomplished);
    connect(m_training, &TrainingSession::refused, this, &TourController::refused);
    connect(m_cameras, &TourCameras::changed, this, &TourController::cameraMissingChanged);
    connect(m_cameras, &TourCameras::changed, this, &TourController::updateDraftHint);
}

TourController::StepKind TourController::kind() const
{
    switch (TourSteps::kind(TourSteps::Step(m_step))) {
    case TourSteps::Kind::Action:
        return ActionStep;
    case TourSteps::Kind::Final:
        return FinalStep;
    case TourSteps::Kind::Info:
        break;
    }
    return InfoStep;
}

QString TourController::target() const
{
    return TourSteps::target(TourSteps::Step(m_step));
}

bool TourController::cameraMissing() const
{
    return m_cameras->state() == TourSteps::Cameras::Missing;
}

TourDialogGuide::Guide TourController::addInputHint(const QVariantMap &draft) const
{
    if (!m_active)
        return {};
    return TourDialogGuide::forAddInput(TourSteps::Step(m_step), draft, m_cameras->state());
}

void TourController::refreshCameras()
{
    if (m_active)
        m_cameras->refresh();
}

bool TourController::actionDone() const
{
    return kind() == ActionStep && m_progress->done(TourSteps::Step(m_step));
}

void TourController::setRehearsal(TourRehearsal *rehearsal)
{
    if (m_rehearsal == rehearsal)
        return;
    if (m_rehearsal)
        disconnect(m_rehearsal, nullptr, this, nullptr);
    m_rehearsal = rehearsal;
    if (rehearsal) {
        connect(rehearsal, &TourRehearsal::readinessChanged, this, &TourController::updateCanDoForMe);
        // O QPointer já está nulo quando destroyed chega.
        connect(rehearsal, &QObject::destroyed, this, &TourController::updateCanDoForMe);
    }
    updateCanDoForMe();
}

void TourController::doForMe()
{
    if (!m_canDoForMe)
        return;
    qCInfo(lcApp) << "Tour: fazer por mim, passo" << m_step + 1;
    m_rehearsal->play(TourSteps::Step(m_step));
}

bool TourController::start()
{
    if (m_active)
        return true;
    if (!m_training->begin())
        return false;
    m_cameras->refresh();
    m_progress->begin();
    m_active = true;
    m_step = TourSteps::Intro;
    qCInfo(lcApp) << "Tour: começou";
    emit activeChanged();
    emit stepChanged();
    updateDraftHint();
    updateCanDoForMe();
    return true;
}

void TourController::next()
{
    if (!m_active || m_step >= TourSteps::Finish)
        return;
    if (kind() == ActionStep && !actionDone())
        return;
    goTo(skipDone(m_step + 1));
}

void TourController::back()
{
    if (m_active && m_step > 0)
        goTo(m_step - 1);
}

void TourController::leave()
{
    if (!m_active)
        return;
    stop();
    if (!m_training->end())
        emit presetsRequested();
}

void TourController::finish()
{
    if (!m_active)
        return;
    stop();
    m_training->end();
    emit newPresetRequested();
}

void TourController::openLink(const QString &page)
{
    if (!m_active)
        return;
    stop();
    m_training->end();
    emit settingsRequested(page);
}

void TourController::showStep(int step)
{
    if (!m_active || !TourSteps::valid(step))
        return;
    if (m_rehearsal)
        m_rehearsal->playBefore(TourSteps::Step(step));
    goTo(step);
}

void TourController::abandon()
{
    if (!m_active)
        return;
    stop();
    m_training->abandon();
}

// Só a ação do passo atual avança; as dos passos à frente ficam guardadas para o pulo.
void TourController::accomplished(int step)
{
    if (m_active && step == m_step)
        goTo(skipDone(m_step + 1));
}

void TourController::goTo(int step)
{
    if (step == m_step)
        return;
    m_step = step;
    emit stepChanged();
    updateDraftHint();
    updateCanDoForMe();
    if (m_step == TourSteps::Finish)
        emit completed();
}

int TourController::skipDone(int step) const
{
    while (step < TourSteps::Finish && TourSteps::isAction(TourSteps::Step(step))
           && m_progress->done(TourSteps::Step(step)))
        ++step;
    return step;
}

void TourController::stop()
{
    m_progress->stop();
    m_active = false;
    emit activeChanged();
    updateDraftHint();
    updateCanDoForMe();
}

void TourController::updateDraftHint()
{
    DraftHint hint;
    if (m_active) {
        const auto step = TourSteps::Step(m_step);
        hint = {TourSteps::suggestedKind(step, m_cameras->state()), TourSteps::newToPreview(step)};
    }
    if (hint == m_draftHint)
        return;
    m_draftHint = hint;
    emit draftHintChanged();
}

// Passo de ação por fazer, com o TourRehearsal pronto para fazê-lo agora.
void TourController::updateCanDoForMe()
{
    const auto step = TourSteps::Step(m_step);
    const bool can = m_active && kind() == ActionStep && !actionDone() && m_rehearsal && m_rehearsal->canPlay(step);
    if (can == m_canDoForMe)
        return;
    m_canDoForMe = can;
    emit canDoForMeChanged();
}

} // namespace fourclip
