// Compilado como Objective-C++ no macOS.
#include "CameraDevices.h"

#if defined(__APPLE__)
#import <AVFoundation/AVFoundation.h>
#endif

namespace take {

QString defaultCameraDeviceId()
{
#if defined(__APPLE__)
    // Listar dispositivos não exige permissão de câmera; só abrir a captura exige.
    AVCaptureDevice *device = [AVCaptureDevice defaultDeviceWithMediaType:AVMediaTypeVideo];
    return device ? QString::fromNSString(device.uniqueID) : QString();
#else
    return {};
#endif
}

} // namespace take
