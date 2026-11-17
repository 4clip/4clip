#include "InputDraft.h"

#include "InputCatalog.h"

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
    const QString kindName = InputKind::displayName(kind).section(QLatin1Char(' '), 0, 0);
    return sourceLabel.isEmpty() ? kindName : QStringLiteral("%1 · %2").arg(kindName, sourceLabel);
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
    return input;
}

QVariantMap fromInput(const Input &input)
{
    const QString sourceLabel = input.detail.section(QStringLiteral(" · "), 1);
    return {
        {KindKey, int(input.kind)},
        {NameKey, input.name},
        {GroupsKey, input.groups},
        {SlideTitleKey, input.slide.title},
        {SlideTextKey, input.slide.body},
        {SettingsKey, input.settings},
        {SourceLabelKey, sourceLabel},
        {MutedKey, input.muted},
    };
}

QString validate(const Input &input)
{
    if (!InputCatalog::isAvailable(input.kind))
        return InputCatalog::info(input.kind).unavailableReason;
    if (input.name.isEmpty())
        return tr("Dê um nome ao input.");

    switch (input.kind) {
    case InputKind::Camera:
        return setting(input, "device").isEmpty() ? tr("Escolha uma câmera.") : QString();
    case InputKind::Screen:
        return setting(input, "display").isEmpty() ? tr("Escolha a tela que será capturada.") : QString();
    case InputKind::Image:
    case InputKind::Video:
        return fileExists(input) ? QString() : tr("Escolha um arquivo que exista neste computador.");
    case InputKind::Title:
    case InputKind::Hymnal:
    case InputKind::Bible:
        return input.slide.isEmpty() ? tr("Escreva o texto que vai aparecer na tela.") : QString();
    default:
        return {};
    }
}

QString defaultName(InputKind::Value kind, int sequence)
{
    const QString kindName = InputKind::displayName(kind).section(QLatin1Char(' '), 0, 0);
    return QStringLiteral("%1 %2").arg(kindName).arg(sequence);
}

} // namespace InputDraft
} // namespace take
