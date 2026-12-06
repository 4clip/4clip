#include "ObsCameraScan.h"

#include "Logging.h"

#include <QtConcurrent/QtConcurrentRun>

#include <utility>

namespace fourclip {

namespace {

// Input::settings["device"] da câmera padrão do sistema (Input.h).
const QLatin1String SystemDefaultCamera("default");

} // namespace

ObsCameraScan::ObsCameraScan()
{
    QObject::connect(&m_watcher, &QFutureWatcherBase::finished, &m_watcher, [this] { finished(); });
}

ObsCameraScan::~ObsCameraScan()
{
    m_watcher.disconnect();
    m_watcher.waitForFinished();
}

void ObsCameraScan::scan(Done done)
{
    m_done = std::move(done);
    if (m_watcher.isRunning()) {
        m_again = true;
        return;
    }
    start();
}

void ObsCameraScan::start()
{
    qCDebug(lcEngine) << "Lendo as câmeras do sistema em segundo plano";
    m_watcher.setFuture(QtConcurrent::run(&PlatformDevices::scanCameras));
}

void ObsCameraScan::finished()
{
    const QList<PlatformDevices::CameraInfo> found = m_watcher.result();
    QList<DeviceInfo> cameras;
    cameras.reserve(found.size());
    for (const PlatformDevices::CameraInfo &camera : found) {
        m_resolutions.insert(camera.device.id, camera.resolutions);
        cameras.append(camera.device);
    }
    if (m_again) { // a lista entregue é a da leitura pedida por último
        m_again = false;
        start();
        return;
    }
    if (m_done)
        m_done(cameras);
}

QStringList ObsCameraScan::resolutionsOf(const QString &device)
{
    if (device == SystemDefaultCamera)
        return PlatformDevices::cameraResolutions(device);
    if (const auto known = m_resolutions.constFind(device); known != m_resolutions.cend())
        return *known;
    const QStringList asked = PlatformDevices::cameraResolutions(device);
    m_resolutions.insert(device, asked);
    return asked;
}

} // namespace fourclip
