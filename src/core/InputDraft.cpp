#include "InputDraft.h"

#include "BrowserUrl.h"
#include "InputCatalog.h"
#include "MediaItem.h"
#include "NdiSource.h"
#include "PluginInput.h"
#include "SlideFiles.h"
#include "StreamUrl.h"

#include <QCoreApplication>
#include <QFileInfo>

namespace fourclip {
namespace InputDraft {

namespace {

const QString KindKey = QStringLiteral("kind");
const QString NameKey = QStringLiteral("name");
const QString GroupsKey = QStringLiteral("groups");
const QString SlideTitleKey = QStringLiteral("slideTitle");
const QString SlideTextKey = QStringLiteral("slideText");
const QString SlideLayoutKey = QStringLiteral("slideLayout");
const QString SettingsKey = QStringLiteral("settings");
const QString SourceLabelKey = QStringLiteral("sourceLabel");
const QString MutedKey = QStringLiteral("muted");
const QString ImageKey = QStringLiteral("image");
const QString PlacementKey = QStringLiteral("placement");
const QString AudioKey = QStringLiteral("audio");
const QString LayersKey = QStringLiteral("layers");
const QString TriggersKey = QStringLiteral("triggers");
const QString TransitionKey = QStringLiteral("transition");
const QString PassphraseKey = QStringLiteral("passphrase");
const QString HasPassphraseKey = QStringLiteral("hasPassphrase");

// Q_DECLARE_TR_FUNCTIONS fixa o contexto: o lupdate grava o mesmo que o Text::tr() procura.
struct Text
{
    Q_DECLARE_TR_FUNCTIONS(InputDraft)
};

QString setting(const Input &input, const char *key)
{
    return input.settings.value(QString::fromLatin1(key)).toString();
}

bool fileExists(const Input &input)
{
    const QString path = setting(input, "file");
    return !path.isEmpty() && QFileInfo::exists(path);
}

// "Câmera · Câmera do MacBook Pro", "Imagem · logo.png"
QString detailFor(InputKind::Value kind, const QString &sourceLabel)
{
    if (kind == InputKind::Plugin || kind == InputKind::Stream)
        return sourceLabel; // o detalhe inteiro: "Hinário · Meu Hinário", "SRT · recebe na porta 9000"
    const QString kindName = InputKind::displayName(kind).section(QLatin1Char(' '), 0, 0);
    return sourceLabel.isEmpty() ? kindName : QStringLiteral("%1 · %2").arg(kindName, sourceLabel);
}

QString validateList(const Input &input)
{
    const QVariantList raw = input.settings.value(QStringLiteral("items")).toList();
    if (raw.isEmpty())
        return Text::tr("Adicione pelo menos um arquivo à lista.");
    for (const QVariant &value : raw) {
        const QString file = value.toMap().value(QStringLiteral("file")).toString();
        MediaItem::Type type;
        if (!MediaItem::typeOf(file, &type))
            return Text::tr("Tipo de arquivo não suportado: %1").arg(QFileInfo(file).fileName());
        if (!QFileInfo::exists(file))
            return Text::tr("Arquivo não encontrado: %1").arg(QFileInfo(file).fileName());
    }
    return {};
}

QString validateSlides(const Input &input)
{
    const QString file = setting(input, "file");
    if (!fileExists(input))
        return Text::tr("Escolha um PDF ou uma apresentação que exista neste computador.");
    if (!SlideFiles::accepts(file))
        return Text::tr("Use um PDF ou uma apresentação do PowerPoint, Keynote ou Impress "
                        "(.pptx, .ppt, .key, .odp).");
    return {};
}

QString validateFile(const Input &input)
{
    const QString file = setting(input, "file");
    if (file.isEmpty())
        return Text::tr("Escolha um arquivo que exista neste computador.");
    return QFileInfo::exists(file) ? QString() : Text::tr("Arquivo não encontrado: %1").arg(QFileInfo(file).fileName());
}

// De onde vem a imagem: câmera, tela, arquivo, lista, texto ou plugin (sem a regra do nome).
QString sourceProblem(const Input &input)
{
    switch (input.kind) {
    case InputKind::Camera:
        return setting(input, "device").isEmpty() ? Text::tr("Escolha uma câmera.") : QString();
    case InputKind::Screen:
        return setting(input, "display").isEmpty() ? Text::tr("Escolha a tela que será capturada.") : QString();
    case InputKind::Image:
    case InputKind::Video:
        return validateFile(input);
    case InputKind::List:
        return validateList(input);
    case InputKind::Slides:
        return validateSlides(input);
    case InputKind::Title:
        return input.slide.isEmpty() ? Text::tr("Escreva o texto que vai aparecer na tela.") : QString();
    case InputKind::Plugin:
        return PluginInput::isValid(input) ? QString() : Text::tr("Input de plugin sem plugin ou tipo definido.");
    case InputKind::Stream:
        return StreamUrl::problem(StreamSource::fromSettings(input.settings), input.secret);
    case InputKind::Network:
        return NdiSource::fromSettings(input.settings).problem();
    case InputKind::Browser:
        return BrowserUrl::problem(setting(input, "url"));
    default:
        return {};
    }
}

// Título: "lower third" no detalhe ("Título · lower third", como nos modelos de preset); tela cheia
// mantém o rótulo que já tinha ("Título · abertura"), menos o de lower third.
QString titleLabel(const Input &input, const QString &previous)
{
    if (input.slide.layout == SlideLayout::LowerThird)
        return Text::tr("lower third");
    return SlideLayouts::guessFromDetail(previous) == SlideLayout::LowerThird ? QString() : previous;
}

// Stream, NDI e Navegador: o detalhe sai do endereço ou do nome da fonte (o QML não precisa
// montar "SRT · recebe na porta 9000", "NDI · PULPITO-CAM (Câmera 1)" nem "Navegador ·
// localhost:3000").
QString sourceLabelOf(const Input &input, const QVariantMap &draft)
{
    if (input.kind == InputKind::Title)
        return titleLabel(input, draft.value(SourceLabelKey).toString());
    if (input.kind == InputKind::Network)
        return NdiSource::fromSettings(input.settings).ndiName;
    if (input.kind == InputKind::Stream)
        return StreamUrl::label(StreamSource::fromSettings(input.settings));
    if (input.kind == InputKind::Browser)
        return BrowserUrl::label(setting(input, "url"));
    return draft.value(SourceLabelKey).toString();
}

} // namespace

Input toInput(const QVariantMap &draft, InputId id)
{
    Input input;
    input.id = id;
    input.kind = static_cast<InputKind::Value>(draft.value(KindKey).toInt());
    input.name = draft.value(NameKey).toString().trimmed();
    input.groups = draft.value(GroupsKey).toStringList();
    input.slide = {draft.value(SlideTitleKey).toString(), draft.value(SlideTextKey).toString(),
                   SlideLayouts::fromName(draft.value(SlideLayoutKey).toString())};
    input.settings = draft.value(SettingsKey).toMap();
    input.muted = draft.value(MutedKey).toBool();
    input.secret = draft.value(PassphraseKey).toString();
    input.detail = detailFor(input.kind, sourceLabelOf(input, draft));
    input.image = ImageAdjust::fromMap(draft.value(ImageKey).toMap());
    input.placement = Placement::fromMap(draft.value(PlacementKey).toMap());
    input.audio = InputAudio::fromMap(draft.value(AudioKey).toMap(), InputAudio::defaultModeFor(input.kind));
    input.layers = InputLayer::fromList(draft.value(LayersKey).toList());
    input.triggers = Trigger::fromList(draft.value(TriggersKey).toList());
    input.transition = Transitions::optionalFromMap(draft.value(TransitionKey).toMap());
    return input;
}

QVariantMap fromInput(const Input &input)
{
    const bool wholeDetail = input.kind == InputKind::Plugin || input.kind == InputKind::Stream;
    const QString sourceLabel = wholeDetail ? input.detail : input.detail.section(QStringLiteral(" · "), 1);
    return {
        {KindKey, int(input.kind)},
        {NameKey, input.name},
        {GroupsKey, input.groups},
        {SlideTitleKey, input.slide.title},
        {SlideTextKey, input.slide.body},
        {SlideLayoutKey, SlideLayouts::name(input.slide.layout)},
        {SettingsKey, input.settings},
        {SourceLabelKey, sourceLabel},
        {MutedKey, input.muted},
        {ImageKey, input.image.toMap()},
        {PlacementKey, input.placement.toMap()},
        {AudioKey, input.audio.toMap()},
        {LayersKey, InputLayer::toList(input.layers)},
        {TriggersKey, Trigger::toList(input.triggers)},
        {TransitionKey, Transitions::optionalToMap(input.transition)},
        {HasPassphraseKey, !input.secret.isEmpty()}, // a senha em si não vai ao QML
    };
}

bool changesSecret(const QVariantMap &draft)
{
    return draft.contains(PassphraseKey);
}

QString validate(const Input &input)
{
    if (!InputCatalog::isAvailable(input.kind))
        return InputCatalog::info(input.kind).unavailableReason;
    if (input.name.isEmpty())
        return Text::tr("Dê um nome ao input.");
    return sourceProblem(input);
}

QString validateSource(const Input &input)
{
    if (!InputCatalog::isAvailable(input.kind))
        return InputCatalog::info(input.kind).unavailableReason;
    return sourceProblem(input);
}

QString defaultName(InputKind::Value kind, int sequence)
{
    const QString kindName = InputKind::displayName(kind).section(QLatin1Char(' '), 0, 0);
    return QStringLiteral("%1 %2").arg(kindName).arg(sequence);
}

} // namespace InputDraft
} // namespace fourclip
