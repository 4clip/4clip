// Compilado como Objective-C++ no macOS.
#include "PlatformDevices.h"

#include "CameraResolution.h"
#include "ObsCameraTypes.h"

#include <QCoreApplication>

#if defined(__APPLE__)
#import <AVFoundation/AVFoundation.h>
#import <AppKit/AppKit.h>
#import <CoreGraphics/CoreGraphics.h>
#endif

namespace fourclip {
namespace PlatformDevices {

#if defined(__APPLE__)

namespace {

QString displayUuid(CGDirectDisplayID display)
{
    CFUUIDRef uuid = CGDisplayCreateUUIDFromDisplayID(display);
    if (!uuid)
        return {};
    CFStringRef text = CFUUIDCreateString(kCFAllocatorDefault, uuid);
    const QString result = QString::fromCFString(text);
    CFRelease(text);
    CFRelease(uuid);
    return result;
}

QString displayName(CGDirectDisplayID display)
{
    for (NSScreen *screen in [NSScreen screens]) {
        NSNumber *number = screen.deviceDescription[@"NSScreenNumber"];
        if (number.unsignedIntValue == display)
            return QString::fromNSString(screen.localizedName);
    }
    return QCoreApplication::translate("MacDevices", "Tela %1").arg(display);
}

} // namespace

QList<DeviceInfo> cameras()
{
    NSArray *types = @[AVCaptureDeviceTypeBuiltInWideAngleCamera, AVCaptureDeviceTypeExternal,
                       AVCaptureDeviceTypeContinuityCamera, AVCaptureDeviceTypeDeskViewCamera];
    AVCaptureDeviceDiscoverySession *session =
        [AVCaptureDeviceDiscoverySession discoverySessionWithDeviceTypes:types
                                                               mediaType:AVMediaTypeVideo
                                                                position:AVCaptureDevicePositionUnspecified];
    QList<DeviceInfo> result;
    for (AVCaptureDevice *device in session.devices)
        result.append({QString::fromNSString(device.uniqueID), QString::fromNSString(device.localizedName)});
    return result;
}

QString defaultCameraId()
{
    AVCaptureDevice *device = [AVCaptureDevice defaultDeviceWithMediaType:AVMediaTypeVideo];
    return device ? QString::fromNSString(device.uniqueID) : QString();
}

QStringList cameraResolutions(const QString &deviceId)
{
    const QString id = deviceId == QLatin1String("default") ? defaultCameraId() : deviceId;
    AVCaptureDevice *device = id.isEmpty() ? nil : [AVCaptureDevice deviceWithUniqueID:id.toNSString()];
    if (!device)
        return {};
    QStringList result;
    for (const QString &resolution : CameraResolution::known()) {
        NSString *preset = ObsCameraTypes::sessionPreset(CameraResolution::size(resolution)).toNSString();
        if ([device supportsAVCaptureSessionPreset:preset])
            result.append(resolution);
    }
    return result;
}

// Roda numa thread do QThreadPool (ObsCameraScan): o pool solta os objetos do AVFoundation
// criados aqui, que nessa thread não teriam quem os soltasse.
QList<CameraInfo> scanCameras()
{
    @autoreleasepool {
        QList<CameraInfo> result;
        for (const DeviceInfo &camera : cameras())
            result.append({camera, cameraResolutions(camera.id)});
        return result;
    }
}

QList<DeviceInfo> displays()
{
    constexpr uint32_t MaxDisplays = 16;
    CGDirectDisplayID ids[MaxDisplays];
    uint32_t count = 0;
    if (CGGetActiveDisplayList(MaxDisplays, ids, &count) != kCGErrorSuccess)
        return {};

    QList<DeviceInfo> result;
    for (uint32_t index = 0; index < count; ++index) {
        const CGDirectDisplayID display = ids[index];
        const QString size = QStringLiteral("%1×%2").arg(CGDisplayPixelsWide(display)).arg(CGDisplayPixelsHigh(display));
        result.append({displayUuid(display), QStringLiteral("%1 (%2)").arg(displayName(display), size)});
    }
    return result;
}

#else

QList<DeviceInfo> cameras() { return {}; }
QString defaultCameraId() { return {}; }
QStringList cameraResolutions(const QString &) { return {}; }
QList<CameraInfo> scanCameras() { return {}; }
QList<DeviceInfo> displays() { return {}; }

#endif

QList<DeviceInfo> forKind(InputKind::Value kind)
{
    switch (kind) {
    case InputKind::Camera: return cameras();
    case InputKind::Screen: return displays();
    default: return {};
    }
}

} // namespace PlatformDevices
} // namespace fourclip
