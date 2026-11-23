#include "ObsCameraTypes.h"

#include "CameraResolution.h"

#include <algorithm>
#include <cstring>

namespace take::ObsCameraTypes {

bool isCameraType(const char *unversionedId)
{
    if (!unversionedId)
        return false;
    return std::any_of(Unversioned.cbegin(), Unversioned.cend(),
                       [unversionedId](const char *type) { return std::strcmp(unversionedId, type) == 0; });
}

QString sessionPreset(QSize size)
{
    return QStringLiteral("AVCaptureSessionPreset%1x%2").arg(size.width()).arg(size.height());
}

bool applyResolution(obs_data_t *settings, const QString &wanted, const QStringList &supported)
{
    const QString resolution = CameraResolution::effective(wanted, supported);
    if (resolution == CameraResolution::automatic())
        return wanted == CameraResolution::automatic();
    obs_data_set_bool(settings, "use_preset", true);
    obs_data_set_string(settings, "preset", sessionPreset(CameraResolution::size(resolution)).toUtf8().constData());
    return true;
}

} // namespace take::ObsCameraTypes
