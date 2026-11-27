#include "Shortcut.h"

#include "OverlayChannels.h"

#include <QVariantMap>

#include <array>
#include <utility>

namespace fourclip {

namespace {

constexpr int GridShortcuts = 9;
const QString PluginKeyPrefix = QStringLiteral("plugin:");

const std::array<std::pair<Shortcut::Action, QLatin1String>, 17> ActionNames{{
    {Shortcut::Action::Cut, QLatin1String("cut")},
    {Shortcut::Action::QuickPlay, QLatin1String("quickPlay")},
    {Shortcut::Action::Transition, QLatin1String("transition")},
    {Shortcut::Action::PreviewInput, QLatin1String("previewInput")},
    {Shortcut::Action::CutInput, QLatin1String("cutInput")},
    {Shortcut::Action::TakeInput, QLatin1String("takeInput")},
    {Shortcut::Action::OverlayToggle, QLatin1String("overlayToggle")},
    {Shortcut::Action::NextItem, QLatin1String("nextItem")},
    {Shortcut::Action::PreviousItem, QLatin1String("previousItem")},
    {Shortcut::Action::FirstItem, QLatin1String("firstItem")},
    {Shortcut::Action::FadeToBlack, QLatin1String("fadeToBlack")},
    {Shortcut::Action::ToggleRecording, QLatin1String("toggleRecording")},
    {Shortcut::Action::ToggleStreaming, QLatin1String("toggleStreaming")},
    {Shortcut::Action::ShowShortcuts, QLatin1String("showShortcuts")},
    {Shortcut::Action::PluginAction, QLatin1String("pluginAction")},
    {Shortcut::Action::SaveReplay, QLatin1String("saveReplay")},
    {Shortcut::Action::ToggleMultiCorder, QLatin1String("toggleMultiCorder")},
}};

Shortcut make(const QString &id, const QString &keys, Shortcut::Action action, int number = 0)
{
    Shortcut shortcut;
    shortcut.id = id;
    shortcut.keys = keys;
    shortcut.action = action;
    shortcut.number = number;
    return shortcut;
}

// O canal no atalho é o número da tela (1…). Atalho do OV4 dos presets antigos não abre.
bool overlayChannelExists(const Shortcut &shortcut)
{
    return shortcut.action != Shortcut::Action::OverlayToggle || isOverlayChannel(shortcut.number - 1);
}

} // namespace

bool Shortcut::usesNumber(Action action)
{
    return action == Action::PreviewInput || action == Action::CutInput || action == Action::TakeInput
        || action == Action::OverlayToggle;
}

bool Shortcut::usesTransition(Action action)
{
    return action == Action::Transition;
}

bool Shortcut::usesPluginAction(Action action)
{
    return action == Action::PluginAction;
}

QString Shortcut::actionName(Action action)
{
    for (const auto &[candidate, name] : ActionNames) {
        if (candidate == action)
            return name;
    }
    return {};
}

bool Shortcut::actionFromName(const QString &name, Action *action)
{
    for (const auto &[candidate, candidateName] : ActionNames) {
        if (candidateName == name) {
            *action = candidate;
            return true;
        }
    }
    return false;
}

QString Shortcut::actionKey(const Shortcut &shortcut)
{
    if (shortcut.action == Action::PluginAction)
        return PluginKeyPrefix + shortcut.pluginAction;
    return actionName(shortcut.action);
}

bool Shortcut::fromActionKey(const QString &key, Action *action, QString *pluginAction)
{
    if (key.startsWith(PluginKeyPrefix)) {
        *action = Action::PluginAction;
        *pluginAction = key.mid(PluginKeyPrefix.size());
        return !pluginAction->isEmpty();
    }
    pluginAction->clear();
    return actionFromName(key, action) && *action != Action::PluginAction;
}

QVariantList Shortcut::toList(const QList<Shortcut> &shortcuts)
{
    QVariantList list;
    for (const Shortcut &shortcut : shortcuts) {
        list.append(QVariantMap{
            {QStringLiteral("id"), shortcut.id},
            {QStringLiteral("keys"), shortcut.keys},
            {QStringLiteral("action"), actionName(shortcut.action)},
            {QStringLiteral("number"), shortcut.number},
            {QStringLiteral("input"), shortcut.input},
            {QStringLiteral("transition"), shortcut.transition},
            {QStringLiteral("pluginAction"), shortcut.pluginAction},
        });
    }
    return list;
}

QList<Shortcut> Shortcut::fromList(const QVariantList &list, bool presetScoped)
{
    QList<Shortcut> shortcuts;
    for (const QVariant &value : list) {
        const QVariantMap map = value.toMap();
        Shortcut shortcut;
        if (!actionFromName(map.value(QStringLiteral("action")).toString(), &shortcut.action))
            continue;
        shortcut.id = map.value(QStringLiteral("id")).toString();
        shortcut.keys = map.value(QStringLiteral("keys")).toString();
        shortcut.number = map.value(QStringLiteral("number")).toInt();
        shortcut.input = map.value(QStringLiteral("input"), NoInput).toInt();
        shortcut.transition = map.value(QStringLiteral("transition")).toString();
        shortcut.pluginAction = map.value(QStringLiteral("pluginAction")).toString();
        shortcut.presetScoped = presetScoped;
        if (shortcut.id.isEmpty() || shortcut.keys.isEmpty())
            continue;
        if ((usesPluginAction(shortcut.action) && shortcut.pluginAction.isEmpty()) || !overlayChannelExists(shortcut))
            continue;
        shortcuts.append(shortcut);
    }
    return shortcuts;
}

QList<Shortcut> Shortcut::defaults()
{
    QList<Shortcut> list{
        make(QStringLiteral("cut"), QStringLiteral("Space"), Action::Cut),
        make(QStringLiteral("quick-play"), QStringLiteral("Return"), Action::QuickPlay),
    };
    for (int n = 1; n <= GridShortcuts; ++n) {
        list.append(make(QStringLiteral("preview-%1").arg(n), QString::number(n), Action::PreviewInput, n));
        // ⌘+número ("Ctrl" no texto portável do Qt é ⌘ no Mac). Shift+número não serve: no Mac
        // ele chega como "!", "@"... e muda com o layout do teclado.
        list.append(make(QStringLiteral("cut-%1").arg(n), QStringLiteral("Ctrl+%1").arg(n), Action::CutInput, n));
    }
    for (int n = 1; n <= OverlayChannelCount; ++n)
        // ⌃+número ("Meta" no texto portável é a tecla Control no Mac).
        list.append(make(QStringLiteral("overlay-%1").arg(n), QStringLiteral("Meta+%1").arg(n), Action::OverlayToggle, n));
    list.append({
        make(QStringLiteral("next-item"), QStringLiteral("Right"), Action::NextItem),
        make(QStringLiteral("previous-item"), QStringLiteral("Left"), Action::PreviousItem),
        make(QStringLiteral("first-item"), QStringLiteral("Home"), Action::FirstItem),
        make(QStringLiteral("ftb"), QStringLiteral("B"), Action::FadeToBlack),
        make(QStringLiteral("record"), QStringLiteral("Ctrl+Shift+R"), Action::ToggleRecording),
        make(QStringLiteral("stream"), QStringLiteral("Ctrl+Shift+L"), Action::ToggleStreaming),
        make(QStringLiteral("help"), QStringLiteral("?"), Action::ShowShortcuts),
        make(QStringLiteral("save-replay"), QStringLiteral("F9"), Action::SaveReplay),
    });
    return list;
}

} // namespace fourclip
