#include "InputKind.h"

#include <QCoreApplication>

namespace fourclip {
namespace InputKind {

QString displayName(Value kind)
{
    switch (kind) {
    case Camera: return QCoreApplication::translate("InputKind", "Câmera");
    case Screen: return QCoreApplication::translate("InputKind", "Captura de tela");
    case Network: return QCoreApplication::translate("InputKind", "NDI");
    case Video: return QCoreApplication::translate("InputKind", "Vídeo e áudio");
    case Image: return QCoreApplication::translate("InputKind", "Imagem e cor");
    case List: return QCoreApplication::translate("InputKind", "Lista / Playlist");
    case Slides: return QCoreApplication::translate("InputKind", "Slides PDF / PowerPoint");
    case Title: return QCoreApplication::translate("InputKind", "Título e lower third");
    case Browser: return QCoreApplication::translate("InputKind", "Navegador");
    case Plugin: return QCoreApplication::translate("InputKind", "Plugin");
    case Stream: return QCoreApplication::translate("InputKind", "Stream (SRT, RTMP, HLS)");
    }
    return {};
}

bool isTextBased(Value kind)
{
    return kind == Title;
}

bool hasAudio(Value kind)
{
    return kind == Camera || kind == Network || kind == Stream || kind == Video || kind == List || kind == Browser;
}

bool bringsLiveFrames(Value kind)
{
    return kind == Camera || kind == Network || kind == Stream;
}

bool receivesFromNetwork(Value kind)
{
    return kind == Network || kind == Stream;
}

} // namespace InputKind
} // namespace fourclip
