#include "NewInputAudio.h"

#include "Input.h"
#include "MediaItem.h"

namespace fourclip {

void NewInputAudio::applyTo(Input &input) const
{
    if (muteCameras && isCameraFeed(input.kind))
        input.muted = true;
}

void NewInputAudio::applyMediaDefaults(Input &input, bool alwaysOnAvailable)
{
    if (!alwaysOnAvailable) {
        input.audio.mode = InputAudio::Mode::FollowVideo;
        return;
    }
    MediaItem::Type type;
    const QString file = input.settings.value(QStringLiteral("file")).toString();
    if (input.kind != InputKind::Video || !MediaItem::typeOf(file, &type) || type != MediaItem::Type::Audio)
        return;
    input.audio.mode = InputAudio::Mode::AlwaysOn;
    input.settings.insert(QStringLiteral("loop"), false);
}

bool NewInputAudio::isCameraFeed(InputKind::Value kind)
{
    return kind == InputKind::Camera || kind == InputKind::Network;
}

} // namespace fourclip
