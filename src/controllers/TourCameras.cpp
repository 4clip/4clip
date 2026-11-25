#include "TourCameras.h"

#include "Logging.h"

namespace fourclip {

TourCameras::TourCameras(Probe probe, QObject *parent)
    : QObject(parent)
    , m_probe(std::move(probe))
{
    Q_ASSERT(m_probe);
}

void TourCameras::refresh()
{
    const auto state = m_probe() ? TourSteps::Cameras::Connected : TourSteps::Cameras::Missing;
    if (state == m_state)
        return;
    m_state = state;
    qCInfo(lcApp) << "Tour: câmera ligada" << (state == TourSteps::Cameras::Connected);
    emit changed();
}

} // namespace fourclip
