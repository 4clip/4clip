#include "ObsCameraTypes.h"

#include "CameraResolution.h"
#include "ObsPlatform.h"

#include <algorithm>
#include <cstring>

namespace fourclip::ObsCameraTypes {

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
    QString resolution = CameraResolution::effective(wanted, supported);
    const bool accepted = resolution == wanted;
    if (resolution == CameraResolution::automatic())
        resolution = ObsPlatform::automaticCameraResolution(supported);
    if (resolution != CameraResolution::automatic())
        ObsPlatform::setCameraResolution(settings, CameraResolution::size(resolution));
    return accepted;
}

} // namespace fourclip::ObsCameraTypes
