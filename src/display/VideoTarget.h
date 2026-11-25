#pragma once

#include "Engine.h"

#include <QObject>
#include <QtQml/qqmlregistration.h>

namespace fourclip {
namespace VideoTarget {
Q_NAMESPACE
QML_ELEMENT

// O que um VideoSurface ou ThumbnailView mostra. No QML: VideoTarget.Program etc.
enum Value {
    Preview,
    Program,
    Input,
    Draft, // prévia do diálogo "Adicionar input" (Engine::setDraftPreview)
};
Q_ENUM_NS(Value)

DisplayTarget toDisplayTarget(Value target, InputId input);

} // namespace VideoTarget
} // namespace fourclip
