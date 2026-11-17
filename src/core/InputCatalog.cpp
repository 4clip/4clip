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
    const QString church = tr("Igreja");

    return {
        {InputKind::Camera, capture, {}},
        {InputKind::Screen, capture, {}},
        {InputKind::Network, capture, tr("NDI e SRT entram junto com as saídas de rede (etapa 4).")},
        {InputKind::Video, media, {}},
        {InputKind::Image, media, {}},
        {InputKind::List, media, tr("Listas e playlists entram depois dos inputs de vídeo e imagem.")},
        {InputKind::Slides, presentation, tr("Slides em PDF/PowerPoint precisam do conversor de páginas (próxima parte).")},
        {InputKind::Title, presentation, {}},
        {InputKind::Browser, presentation,
         tr("O navegador do OBS traz outro Qt junto; ele entra quando compilarmos a libobs (etapa de empacotamento).")},
        {InputKind::Hymnal, church, {}},
        {InputKind::Bible, church, {}},
    };
}

InputKindInfo info(InputKind::Value kind)
{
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
