#include "InputDraft.h"

#include "InputCatalog.h"
#include "MediaItem.h"
#include "PluginInput.h"

#include <QCoreApplication>
#include <QFileInfo>

namespace take {
namespace InputDraft {

namespace {

const QString KindKey = QStringLiteral("kind");
const QString NameKey = QStringLiteral("name");
const QString GroupsKey = QStringLiteral("groups");
const QString SlideTitleKey = QStringLiteral("slideTitle");
const QString SlideTextKey = QStringLiteral("slideText");
const QString SettingsKey = QStringLiteral("settings");
const QString SourceLabelKey = QStringLiteral("sourceLabel");
const QString MutedKey = QStringLiteral("muted");
const QString ImageKey = QStringLiteral("image");
const QString PlacementKey = QStringLiteral("placement");
const QString AudioKey = QStringLiteral("audio");
const QString LayersKey = QStringLiteral("layers");
const QString TriggersKey = QStringLiteral("triggers");
const QString TransitionKey = QStringLiteral("transition");

QString tr(const char *text)
{
    return QCoreApplication::translate("InputDraft", text);
}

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
    if (kind == InputKind::Plugin)
        return sourceLabel; // o plugin escreve o detalhe inteiro ("Hinário · Meu Hinário")
    const QString kindName = InputKind::displayName(kind).section(QLatin1Char(' '), 0, 0);
    return sourceLabel.isEmpty() ? kindName : QStringLiteral("%1 · %2").arg(kindName, sourceLabel);
}

QString validateList(const Input &input)
{
    const QVariantList raw = input.settings.value(QStringLiteral("items")).toList();
    if (raw.isEmpty())
        return tr("Adicione pelo menos um arquivo à lista.");
    for (const QVariant &value : raw) {
        const QString file = value.toMap().value(QStringLiteral("file")).toString();
        MediaItem::Type type;
        if (!MediaItem::typeOf(file, &type))
            return tr("Tipo de arquivo não suportado: %1").arg(QFileInfo(file).fileName());
        if (!QFileInfo::exists(file))
            return tr("Arquivo não encontrado: %1").arg(QFileInfo(file).fileName());
    }
    return {};
}

QString validateSlides(const Input &input)
{
    const QString file = setting(input, "file");
    if (!fileExists(input))
        return tr("Escolha um arquivo PDF que exista neste computador.");
    if (QFileInfo(file).suffix().compare(QLatin1String("pdf"), Qt::CaseInsensitive) != 0)
        return tr("Por enquanto só PDF. No PowerPoint ou Keynote, exporte a apresentação como PDF.");
    return {};
}

QString validateFile(const Input &input)
{
    const QString file = setting(input, "file");
    if (file.isEmpty())
        return tr("Escolha um arquivo que exista neste computador.");
    return QFileInfo::exists(file) ? QString() : tr("Arquivo não encontrado: %1").arg(QFileInfo(file).fileName());
}

// De onde vem a imagem: câmera, tela, arquivo, lista, texto ou plugin (sem a regra do nome).
QString sourceProblem(const Input &input)
{
    switch (input.kind) {
    case InputKind::Camera:
        return setting(input, "device").isEmpty() ? tr("Escolha uma câmera.") : QString();
    case InputKind::Screen:
        return setting(input, "display").isEmpty() ? tr("Escolha a tela que será capturada.") : QString();
    case InputKind::Image:
    case InputKind::Video:
        return validateFile(input);
    case InputKind::List:
        return validateList(input);
    case InputKind::Slides:
        return validateSlides(input);
    case InputKind::Title:
        return input.slide.isEmpty() ? tr("Escreva o texto que vai aparecer na tela.") : QString();
    case InputKind::Plugin:
        return PluginInput::isValid(input) ? QString() : tr("Input de plugin sem plugin ou tipo definido.");
    default:
        return {};
    }
}

} // namespace

Input toInput(const QVariantMap &draft, InputId id)
{
    Input input;
    input.id = id;
    input.kind = static_cast<InputKind::Value>(draft.value(KindKey).toInt());
    input.name = draft.value(NameKey).toString().trimmed();
    input.groups = draft.value(GroupsKey).toStringList();
    input.slide = {draft.value(SlideTitleKey).toString(), draft.value(SlideTextKey).toString()};
    input.settings = draft.value(SettingsKey).toMap();
    input.muted = draft.value(MutedKey).toBool();
    input.detail = detailFor(input.kind, draft.value(SourceLabelKey).toString());
    input.image = ImageAdjust::fromMap(draft.value(ImageKey).toMap());
    input.placement = Placement::fromMap(draft.value(PlacementKey).toMap());
    input.audio = InputAudio::fromMap(draft.value(AudioKey).toMap());
    input.layers = InputLayer::fromList(draft.value(LayersKey).toList());
    input.triggers = Trigger::fromList(draft.value(TriggersKey).toList());
    input.transition = Transitions::optionalFromMap(draft.value(TransitionKey).toMap());
    return input;
}

QVariantMap fromInput(const Input &input)
{
    const QString sourceLabel =
        input.kind == InputKind::Plugin ? input.detail : input.detail.section(QStringLiteral(" · "), 1);
    return {
        {KindKey, int(input.kind)},
        {NameKey, input.name},
        {GroupsKey, input.groups},
        {SlideTitleKey, input.slide.title},
        {SlideTextKey, input.slide.body},
        {SettingsKey, input.settings},
        {SourceLabelKey, sourceLabel},
        {MutedKey, input.muted},
        {ImageKey, input.image.toMap()},
        {PlacementKey, input.placement.toMap()},
        {AudioKey, input.audio.toMap()},
        {LayersKey, InputLayer::toList(input.layers)},
        {TriggersKey, Trigger::toList(input.triggers)},
        {TransitionKey, Transitions::optionalToMap(input.transition)},
    };
}

QString validate(const Input &input)
{
    if (!InputCatalog::isAvailable(input.kind))
        return InputCatalog::info(input.kind).unavailableReason;
    if (input.name.isEmpty())
        return tr("Dê um nome ao input.");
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
} // namespace take
