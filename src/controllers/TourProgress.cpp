#include "TourProgress.h"

#include "InputModel.h"
#include "Logging.h"
#include "OverlayController.h"
#include "SwitcherController.h"

namespace take {

namespace {

constexpr int TitleOverlayChannel = 0; // "Overlay 1" na tela

} // namespace

TourProgress::TourProgress(Parts parts, QObject *parent)
    : QObject(parent)
    , m_parts(parts)
{
    Q_ASSERT(parts.inputs && parts.switcher && parts.overlays);
    watch();
}

void TourProgress::watch()
{
    const auto changed = [this] { check(); };
    connect(m_parts.inputs, &InputModel::rowsInserted, this, changed);
    connect(m_parts.inputs, &InputModel::modelReset, this, changed);
    connect(m_parts.inputs, &InputModel::dataChanged, this, changed);
    connect(m_parts.switcher, &SwitcherController::previewIdChanged, this, changed);
    connect(m_parts.switcher, &SwitcherController::programIdChanged, this, changed);
    connect(m_parts.overlays, &OverlayController::channelsChanged, this, changed);
}

void TourProgress::begin()
{
    m_done.clear();
    m_tracking = true;
    check();
}

void TourProgress::stop()
{
    m_tracking = false;
}

void TourProgress::check()
{
    if (!m_tracking)
        return;
    for (int index = 0; index < TourSteps::Count; ++index) {
        const auto step = TourSteps::Step(index);
        if (TourSteps::isAction(step) && !done(step) && holds(step))
            mark(step);
    }
}

void TourProgress::mark(TourSteps::Step step)
{
    for (TourSteps::Step implied : TourSteps::implied(step)) {
        if (!done(implied))
            mark(implied);
    }
    m_done.insert(int(step));
    qCInfo(lcApp) << "Tour: passo feito" << int(step) + 1;
    emit accomplished(int(step));
}

bool TourProgress::holds(TourSteps::Step step) const
{
    switch (step) {
    case TourSteps::AddCamera:
        return m_parts.inputs->countOfKind(InputKind::Camera) > 0;
    case TourSteps::AddTitle:
        return m_parts.inputs->countOfKind(InputKind::Title) > 0;
    case TourSteps::CameraToPreview:
        return isKind(m_parts.switcher->previewId(), InputKind::Camera);
    case TourSteps::CameraToProgram:
        return isKind(m_parts.switcher->programId(), InputKind::Camera);
    case TourSteps::TitleOverlay:
        return isKind(m_parts.overlays->channels()[TitleOverlayChannel], InputKind::Title);
    default:
        return false;
    }
}

bool TourProgress::isKind(InputId input, InputKind::Value kind) const
{
    const Input *found = m_parts.inputs->find(input);
    return found && found->kind == kind;
}

} // namespace take
