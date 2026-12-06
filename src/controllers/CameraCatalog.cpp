#include "CameraCatalog.h"

#include "DeviceLabels.h"
#include "Logging.h"

#include <QVariantMap>

namespace fourclip {

namespace {

// Input::settings["device"] da câmera padrão do sistema (Input.h; os modelos de preset usam).
const QLatin1String SystemDefaultCamera("default");

} // namespace

CameraCatalog::CameraCatalog(Engine *engine, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
{
    Q_ASSERT(engine);
    connect(engine, &Engine::camerasScanned, this, &CameraCatalog::take);
}

QList<DeviceInfo> CameraCatalog::list() const
{
    QStringList names;
    names.reserve(m_cameras.size());
    for (const DeviceInfo &camera : m_cameras)
        names.append(camera.name);
    const QStringList labels = DeviceLabels::distinct(names);
    QList<DeviceInfo> result;
    result.reserve(m_cameras.size());
    for (qsizetype index = 0; index < m_cameras.size(); ++index)
        result.append({m_cameras.at(index).id, labels.at(index)});
    return result;
}

QVariantList CameraCatalog::devices() const
{
    QVariantList result;
    for (const DeviceInfo &camera : list())
        result.append(QVariantMap{{QStringLiteral("id"), camera.id}, {QStringLiteral("name"), camera.name}});
    return result;
}

QString CameraCatalog::firstFree(const QStringList &used) const
{
    if (m_cameras.isEmpty())
        return {};
    const auto isUsed = [&](qsizetype index) {
        return used.contains(m_cameras.at(index).id) || (index == 0 && used.contains(SystemDefaultCamera));
    };
    for (qsizetype index = 0; index < m_cameras.size(); ++index) {
        if (!isUsed(index))
            return m_cameras.at(index).id;
    }
    return m_cameras.constFirst().id;
}

void CameraCatalog::refresh()
{
    if (m_engine)
        m_engine->scanCameras();
}

void CameraCatalog::retranslate()
{
    if (!m_cameras.isEmpty())
        emit changed();
}

void CameraCatalog::take(const QList<DeviceInfo> &cameras)
{
    if (m_scanned && cameras == m_cameras)
        return;
    // Nome e id de cada uma no log: duas placas iguais têm o mesmo nome e ids diferentes.
    qCInfo(lcApp) << "Câmeras do sistema:" << cameras.size();
    for (const DeviceInfo &camera : cameras)
        qCInfo(lcApp) << "  câmera" << camera.name << camera.id;
    m_cameras = cameras;
    m_scanned = true;
    emit changed();
}

} // namespace fourclip
