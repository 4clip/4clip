#include "DraftPreview.h"

#include "BrowserSource.h"
#include "InputCatalog.h"
#include "InputDraft.h"
#include "NdiSource.h"
#include "PluginInput.h"
#include "StreamSource.h"
#include "StreamUrl.h"

namespace airo {
namespace DraftPreview {

namespace {

QString setting(const Input &draft, const char *key)
{
    return draft.settings.value(QString::fromLatin1(key)).toString();
}

bool usesFile(InputKind::Value kind)
{
    return kind == InputKind::Image || kind == InputKind::Video || kind == InputKind::Slides;
}

// Se o operador já escolheu de onde vem a imagem do input.
bool hasSource(const Input &draft)
{
    switch (draft.kind) {
    case InputKind::Camera: return !setting(draft, "device").isEmpty();
    case InputKind::Screen: return !setting(draft, "display").isEmpty();
    case InputKind::List: return !draft.settings.value(QStringLiteral("items")).toList().isEmpty();
    case InputKind::Title: return !draft.slide.isEmpty();
    case InputKind::Network: return !NdiSource::fromSettings(draft.settings).ndiName.isEmpty();
    case InputKind::Stream:
    case InputKind::Browser: return !setting(draft, "url").isEmpty();
    default: return usesFile(draft.kind) && !setting(draft, "file").isEmpty();
    }
}

// Aparelho que só aceita uma sessão de captura por vez (chave em Input::settings), ou vazio.
QString exclusiveDeviceKey(InputKind::Value kind)
{
    return kind == InputKind::Camera ? QStringLiteral("device") : QString();
}

} // namespace

Check check(const Input &draft)
{
    // Quem desenha a prévia de um rascunho de plugin é o próprio plugin (se ele oferece).
    if (draft.kind == InputKind::Plugin)
        return {PluginInput::isValid(draft) ? Status::Ready : Status::Unsupported, {}};
    if (!InputCatalog::isAvailable(draft.kind))
        return {Status::Unsupported, {}};
    if (!hasSource(draft))
        return {Status::Empty, {}};
    const QString problem = InputDraft::validateSource(draft);
    return problem.isEmpty() ? Check{Status::Ready, {}} : Check{Status::Problem, problem};
}

Feed feedOf(InputKind::Value kind)
{
    switch (kind) {
    case InputKind::Camera:
    case InputKind::Screen:
    case InputKind::Network:
    case InputKind::Stream: return Feed::Capture;
    case InputKind::Image:
    case InputKind::Video: return Feed::File;
    default: return Feed::Generated;
    }
}

InputId sharedCapture(const Input &draft, const QList<Input> &inputs)
{
    // SRT listener: a porta só abre uma vez (o rascunho não tiraria a do input que já escuta).
    if (const Input *listener = StreamUrl::portTakenBy(draft, inputs))
        return listener->id;
    const QString key = exclusiveDeviceKey(draft.kind);
    const QString device = draft.settings.value(key).toString();
    if (key.isEmpty() || device.isEmpty())
        return NoInput;
    for (const Input &input : inputs) {
        if (input.kind == draft.kind && input.settings.value(key).toString() == device)
            return input.id;
    }
    return NoInput;
}

Input sourceOf(const Input &draft)
{
    Input source;
    source.kind = draft.kind;
    source.name = InputKind::displayName(draft.kind);
    source.detail = draft.detail;
    source.slide = draft.slide;
    source.settings = draft.settings;
    source.secret = draft.secret;
    source.muted = true;
    return source;
}

Input frameSource(const QString &imageFile)
{
    Input source;
    source.kind = InputKind::Image;
    source.name = InputKind::displayName(InputKind::Plugin);
    source.settings = {{QStringLiteral("file"), imageFile}, {QStringLiteral("fit"), QStringLiteral("fill")}};
    source.muted = true;
    return source;
}

bool sameSource(const Input &a, const Input &b)
{
    // "Permitir interação" do Navegador não muda a fonte (BrowserSource::engineSettings), nem o
    // "Receber o áudio" do Stream: o rascunho já é mudo (StreamSource::connectionSettings).
    const auto engineSettings = [](const Input &input) {
        return StreamSource::connectionSettings(BrowserSource::engineSettings(input.settings));
    };
    return a.kind == b.kind && engineSettings(a) == engineSettings(b)
           && a.secret == b.secret && a.slide.title == b.slide.title && a.slide.body == b.slide.body;
}

} // namespace DraftPreview
} // namespace airo
