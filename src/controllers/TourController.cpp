#include "TourController.h"

#include "Logging.h"
#include "TourProgress.h"
#include "TourRehearsal.h"
#include "TrainingSession.h"

namespace take {

TourController::TourController(TrainingSession *training, TourProgress *progress, QObject *parent)
    : QObject(parent)
    , m_training(training)
    , m_progress(progress)
{
    Q_ASSERT(training && progress);
    connect(progress, &TourProgress::accomplished, this, &TourController::accomplished);
    connect(training, &TrainingSession::refused, this, &TourController::refused);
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

bool TourController::actionDone() const
{
    return kind() == ActionStep && m_progress->done(TourSteps::Step(m_step));
}

bool TourController::start()
{
    if (m_active)
        return true;
    if (!m_training->begin())
        return false;
    m_progress->begin();
    m_active = true;
    m_step = TourSteps::Intro;
    qCInfo(lcApp) << "Tour: começou";
    emit activeChanged();
    emit stepChanged();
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
}

} // namespace take
