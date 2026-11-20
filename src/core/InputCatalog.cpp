#include "InputCatalog.h"

#include <QCoreApplication>

#include <algorithm>

namespace take {
namespace InputCatalog {

namespace {

// Q_DECLARE_TR_FUNCTIONS fixa o contexto: o lupdate grava o mesmo que o Text::tr() procura.
struct Text
{
    Q_DECLARE_TR_FUNCTIONS(InputCatalog)
};

} // namespace

QList<InputKindInfo> all()
{
    const QString capture = Text::tr("Câmeras e captura");
    const QString media = Text::tr("Mídia");
    const QString presentation = Text::tr("Apresentação");

    return {
        {InputKind::Camera, capture, {}},
        {InputKind::Screen, capture, {}},
        {InputKind::Stream, capture, {}},
        {InputKind::Network, capture,
         Text::tr("O NDI precisa do runtime do NDI instalado neste computador; "
                  "ele entra junto com as saídas NDI (etapa 4).")},
        {InputKind::Video, media, {}},
        {InputKind::Image, media, {}},
        {InputKind::List, media, {}},
        {InputKind::Slides, presentation, {}},
        {InputKind::Title, presentation, {}},
        {InputKind::Browser, presentation, {}},
    };
}

InputKindInfo info(InputKind::Value kind)
{
    // Tipos de plugin entram no trilho pelo PluginRegistry, não por esta lista.
    if (kind == InputKind::Plugin)
        return {kind, Text::tr("Plugins"), {}};
    const QList<InputKindInfo> kinds = all();
    const auto it = std::find_if(kinds.cbegin(), kinds.cend(),
                                 [kind](const InputKindInfo &candidate) { return candidate.kind == kind; });
    return it != kinds.cend() ? *it : InputKindInfo{kind, {}, Text::tr("Tipo desconhecido.")};
}

bool isAvailable(InputKind::Value kind)
{
    return info(kind).unavailableReason.isEmpty();
}

} // namespace InputCatalog
} // namespace take
