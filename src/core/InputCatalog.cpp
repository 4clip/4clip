#include "InputCatalog.h"

#include <QCoreApplication>

#include <algorithm>

namespace take {
namespace InputCatalog {

namespace {

QString tr(const char *text)
{
    return QCoreApplication::translate("InputCatalog", text);
}

} // namespace

QList<InputKindInfo> all()
{
    const QString capture = tr("Câmeras e captura");
    const QString media = tr("Mídia");
    const QString presentation = tr("Apresentação");

    return {
        {InputKind::Camera, capture, {}},
        {InputKind::Screen, capture, {}},
        {InputKind::Stream, capture, {}},
        {InputKind::Network, capture,
         tr("O NDI precisa do runtime do NDI instalado neste computador; ele entra junto com as saídas NDI (etapa 4).")},
        {InputKind::Video, media, {}},
        {InputKind::Image, media, {}},
        {InputKind::List, media, {}},
        {InputKind::Slides, presentation, {}},
        {InputKind::Title, presentation, {}},
        {InputKind::Browser, presentation,
         tr("O navegador do OBS traz outro Qt junto; ele entra quando compilarmos a libobs (etapa de empacotamento).")},
    };
}

InputKindInfo info(InputKind::Value kind)
{
    // Tipos de plugin entram no trilho pelo PluginRegistry, não por esta lista.
    if (kind == InputKind::Plugin)
        return {kind, tr("Plugins"), {}};
    const QList<InputKindInfo> kinds = all();
    const auto it = std::find_if(kinds.cbegin(), kinds.cend(),
                                 [kind](const InputKindInfo &candidate) { return candidate.kind == kind; });
    return it != kinds.cend() ? *it : InputKindInfo{kind, {}, tr("Tipo desconhecido.")};
}

bool isAvailable(InputKind::Value kind)
{
    return info(kind).unavailableReason.isEmpty();
}

} // namespace InputCatalog
} // namespace take
