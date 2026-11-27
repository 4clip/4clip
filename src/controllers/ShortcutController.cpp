#include "ShortcutController.h"

#include "InputModel.h"
#include "Logging.h"
#include "MidiTexts.h"
#include "PluginActions.h"
#include "Project.h"
#include "ShortcutRunner.h"

#include <QKeySequence>
#include <QSettings>
#include <QSet>
#include <QUuid>

#include <algorithm>

namespace fourclip {

namespace {

const QString GlobalKey = QStringLiteral("shortcuts/global");

QString newId()
{
    return QUuid::createUuid().toString(QUuid::WithoutBraces);
}

} // namespace

ShortcutController::ShortcutController(QSettings *settings, InputModel *inputs, ShortcutRunner *runner,
                                       QObject *parent)
    : QObject(parent)
    , m_settings(settings)
    , m_inputs(inputs)
    , m_runner(runner)
{
    Q_ASSERT(settings && inputs && runner);
    connect(runner, &ShortcutRunner::stopConfirmationRequested, this, &ShortcutController::stopConfirmationRequested);
    connect(runner, &ShortcutRunner::cheatSheetRequested, this, &ShortcutController::cheatSheetRequested);
    // Input apagado: os atalhos do preset que apontavam para ele saem (o id pode ser reaproveitado).
    connect(inputs, &QAbstractItemModel::rowsRemoved, this, &ShortcutController::dropRemovedInputs);
    // Sem nada guardado ainda: os atalhos de fábrica.
    m_global = m_settings->contains(GlobalKey)
                   ? Shortcut::fromList(m_settings->value(GlobalKey).toList(), false)
                   : Shortcut::defaults();
    makeIdsUnique(m_global, {});
}

void ShortcutController::reset(const QList<Shortcut> &presetShortcuts)
{
    m_preset = presetShortcuts;
    for (Shortcut &shortcut : m_preset)
        shortcut.presetScoped = true;
    makeIdsUnique(m_preset, m_global);
    emit changed();
}

void ShortcutController::setPluginActions(PluginActions *plugins)
{
    m_plugins = plugins;
    pluginActionsChanged();
}

QVariantList ShortcutController::shortcuts() const
{
    QVariantList list;
    for (const Shortcut &shortcut : all())
        list.append(describe(shortcut));
    return list;
}

QVariantList ShortcutController::actions() const
{
    QVariantList list;
    for (int value = int(Shortcut::Action::Cut); value <= int(Shortcut::Action::ToggleMultiCorder); ++value) {
        const auto action = static_cast<Shortcut::Action>(value);
        if (action == Shortcut::Action::PluginAction)
            continue; // cada ação de plugin entra com a própria chave (appendPluginActions)
        list.append(QVariantMap{
            {QStringLiteral("action"), Shortcut::actionName(action)},
            {QStringLiteral("label"), actionLabel(action)},
            {QStringLiteral("needsNumber"), Shortcut::usesNumber(action)},
            {QStringLiteral("needsTransition"), Shortcut::usesTransition(action)},
        });
    }
    appendPluginActions(list);
    return list;
}

void ShortcutController::appendPluginActions(QVariantList &list) const
{
    if (!m_plugins)
        return;
    for (const PluginActions::Info &info : m_plugins->actionList()) {
        Shortcut shortcut;
        shortcut.action = Shortcut::Action::PluginAction;
        shortcut.pluginAction = info.id;
        list.append(QVariantMap{
            {QStringLiteral("action"), Shortcut::actionKey(shortcut)},
            {QStringLiteral("label"), info.label},
            {QStringLiteral("needsNumber"), false},
            {QStringLiteral("needsTransition"), false},
        });
    }
}

void ShortcutController::setSuspended(bool on)
{
    if (m_suspended == on)
        return;
    m_suspended = on;
    // O diálogo onde se gravava fechou: a próxima tecla na tela principal é um atalho de verdade.
    if (!on)
        cancelRecording();
    emit suspendedChanged();
}

bool ShortcutController::handleKey(const QString &keys)
{
    if (m_recording) {
        // Esc sozinho desiste da gravação (não vira atalho).
        if (keys == QLatin1String("Esc")) {
            cancelRecording();
            return true;
        }
        m_recording = false;
        m_recordedKeys = keys;
        emit recordingChanged();
        return true;
    }
    if (m_suspended)
        return false;
    const Shortcut *shortcut = find(keys);
    if (!shortcut)
        return false;
    qCDebug(lcSwitcher) << "Atalho" << keys << Shortcut::actionName(shortcut->action);
    m_runner->run(*shortcut);
    return true;
}

bool ShortcutController::wants(const QString &keys) const
{
    return m_recording || (!m_suspended && find(keys));
}

void ShortcutController::startRecording()
{
    m_recording = true;
    m_recordedKeys.clear();
    emit recordingChanged();
}

void ShortcutController::cancelRecording()
{
    if (!m_recording)
        return;
    m_recording = false;
    emit recordingChanged();
}

QString ShortcutController::add(const QVariantMap &fields)
{
    Shortcut shortcut;
    shortcut.id = newId();
    if (!fill(shortcut, fields))
        return {};
    (shortcut.presetScoped ? m_preset : m_global).append(shortcut);
    if (!shortcut.presetScoped)
        saveGlobal();
    emit changed();
    return shortcut.id;
}

bool ShortcutController::update(const QString &id, const QVariantMap &fields)
{
    QList<Shortcut> *list = listOf(id);
    if (!list)
        return false;
    const auto at = std::find_if(list->begin(), list->end(), [&id](const Shortcut &item) { return item.id == id; });
    Shortcut edited = *at;
    if (!fill(edited, fields))
        return false;
    if (edited.presetScoped == at->presetScoped) {
        *at = edited; // mesma lista: mantém a posição (e a prioridade)
    } else {
        // Mudou de escopo (geral ↔ preset): id novo, para não colidir com um padrão restaurado.
        list->erase(at);
        edited.id = newId();
        (edited.presetScoped ? m_preset : m_global).append(edited);
    }
    saveGlobal();
    emit changed();
    return true;
}

void ShortcutController::remove(const QString &id)
{
    QList<Shortcut> *list = listOf(id);
    if (!list)
        return;
    list->removeIf([&id](const Shortcut &shortcut) { return shortcut.id == id; });
    if (list == &m_global)
        saveGlobal();
    emit changed();
}

void ShortcutController::restoreDefaults()
{
    m_global = Shortcut::defaults();
    saveGlobal();
    emit changed();
}

QString ShortcutController::conflictFor(const QString &keys, const QString &exceptId) const
{
    const QString reserved = reservedBy(keys);
    if (!reserved.isEmpty())
        return reserved;
    for (const Shortcut &shortcut : all()) {
        if (shortcut.keys == keys && shortcut.id != exceptId)
            return labelOf(shortcut);
    }
    return {};
}

QString ShortcutController::keysFor(const QString &action, int number) const
{
    Shortcut::Action wanted;
    QString pluginAction;
    if (!Shortcut::fromActionKey(action, &wanted, &pluginAction))
        return {};
    for (const Shortcut &shortcut : all()) {
        if (shortcut.action == wanted && shortcut.pluginAction == pluginAction && shortcut.number == number
            && shortcut.input == NoInput && !MidiMessage::isTrigger(shortcut.keys))
            return keysText(shortcut.keys);
    }
    return {};
}

QString ShortcutController::keysText(const QString &keys)
{
    if (keys == QLatin1String("Space"))
        return tr("Espaço");
    if (MidiMessage::isTrigger(keys)) {
        const std::optional<MidiMessage> message = MidiMessage::fromTrigger(keys);
        return message ? MidiTexts::message(*message) : tr("MIDI");
    }
    return QKeySequence::fromString(keys, QKeySequence::PortableText).toString(QKeySequence::NativeText);
}

// Teclas que o 4clip ou o sistema já usam fora dos atalhos editáveis.
QString ShortcutController::reservedBy(const QString &keys)
{
    if (keys == QLatin1String("Ctrl+S"))
        return tr("Salvar preset");
    if (keys == QLatin1String("Ctrl+O"))
        return tr("Abrir presets");
    if (keys == QLatin1String("Ctrl+,"))
        return tr("Abrir configurações");
    if (keys == QLatin1String("Ctrl+Q") || keys == QLatin1String("Ctrl+H") || keys == QLatin1String("Ctrl+M")
        || keys == QLatin1String("Ctrl+W"))
        return tr("Atalho do sistema");
    return {};
}

// Os do preset primeiro: com as mesmas teclas, o do preset vale.
const Shortcut *ShortcutController::find(const QString &keys) const
{
    for (const QList<Shortcut> *list : {&m_preset, &m_global}) {
        for (const Shortcut &shortcut : *list) {
            if (shortcut.keys == keys)
                return &shortcut;
        }
    }
    return nullptr;
}

QList<Shortcut> *ShortcutController::listOf(const QString &id)
{
    const auto hasId = [&id](const Shortcut &shortcut) { return shortcut.id == id; };
    for (QList<Shortcut> *list : {&m_preset, &m_global}) {
        if (std::any_of(list->cbegin(), list->cend(), hasId))
            return list;
    }
    return nullptr;
}

// Ids repetidos (na lista ou com `others`) viram ids novos: editar ou remover um não mexe no outro.
void ShortcutController::makeIdsUnique(QList<Shortcut> &list, const QList<Shortcut> &others)
{
    QSet<QString> seen;
    for (const Shortcut &shortcut : others)
        seen.insert(shortcut.id);
    for (Shortcut &shortcut : list) {
        if (seen.contains(shortcut.id))
            shortcut.id = newId();
        seen.insert(shortcut.id);
    }
}

void ShortcutController::dropRemovedInputs()
{
    const auto gone = [this](const Shortcut &shortcut) {
        return shortcut.input != NoInput && !m_inputs->contains(shortcut.input);
    };
    if (m_preset.removeIf(gone) > 0)
        emit changed();
}

// Valida e aplica os campos vindos do QML; false se faltar algo (teclas, função, alvo).
bool ShortcutController::fill(Shortcut &shortcut, const QVariantMap &fields) const
{
    if (fields.contains(QStringLiteral("action"))
        && !Shortcut::fromActionKey(fields.value(QStringLiteral("action")).toString(), &shortcut.action,
                                    &shortcut.pluginAction))
        return false;
    shortcut.keys = fields.value(QStringLiteral("keys"), shortcut.keys).toString();
    shortcut.number = fields.value(QStringLiteral("number"), shortcut.number).toInt();
    shortcut.input = fields.value(QStringLiteral("input"), shortcut.input).toInt();
    shortcut.transition = fields.value(QStringLiteral("transition"), shortcut.transition).toString();
    shortcut.presetScoped = fields.value(QStringLiteral("presetScoped"), shortcut.presetScoped).toBool();
    // O que a função não usa fica vazio (senão keysFor e as dicas dos botões não acham o atalho).
    if (!Shortcut::usesNumber(shortcut.action)) {
        shortcut.number = 0;
        // Ação de plugin pode apontar um input (senão vale o input do plugin no ar).
        if (!Shortcut::usesPluginAction(shortcut.action))
            shortcut.input = NoInput;
    }
    if (!Shortcut::usesTransition(shortcut.action))
        shortcut.transition.clear();
    if (shortcut.input != NoInput && !m_inputs->contains(shortcut.input))
        return false;
    // Input específico só existe no preset aberto: o atalho vai para o preset.
    if (shortcut.input != NoInput)
        shortcut.presetScoped = true;
    return !shortcut.keys.isEmpty() && targetIsValid(shortcut);
}

bool ShortcutController::targetIsValid(const Shortcut &shortcut)
{
    switch (shortcut.action) {
    case Shortcut::Action::OverlayToggle: return shortcut.number >= 1 && shortcut.number <= OverlayChannelCount;
    case Shortcut::Action::PreviewInput:
    case Shortcut::Action::CutInput:
    case Shortcut::Action::TakeInput: return shortcut.input != NoInput || shortcut.number > 0;
    case Shortcut::Action::Transition: return !shortcut.transition.isEmpty();
    default: return true;
    }
}

QVariantMap ShortcutController::describe(const Shortcut &shortcut) const
{
    const std::optional<MidiMessage> midi = MidiMessage::fromTrigger(shortcut.keys);
    return {
        {QStringLiteral("id"), shortcut.id},
        {QStringLiteral("keys"), shortcut.keys},
        {QStringLiteral("keysText"), keysText(shortcut.keys)},
        {QStringLiteral("midiDevice"), midi ? midi->device : QString()},
        {QStringLiteral("padText"), midi ? MidiTexts::pad(*midi) : QString()},
        {QStringLiteral("action"), Shortcut::actionKey(shortcut)},
        {QStringLiteral("actionLabel"), labelOf(shortcut)},
        {QStringLiteral("number"), shortcut.number},
        {QStringLiteral("input"), shortcut.input},
        {QStringLiteral("transition"), shortcut.transition},
        {QStringLiteral("targetText"), targetText(shortcut)},
        {QStringLiteral("presetScoped"), shortcut.presetScoped},
        {QStringLiteral("conflict"), !conflictFor(shortcut.keys, shortcut.id).isEmpty()},
    };
}

QString ShortcutController::labelOf(const Shortcut &shortcut) const
{
    if (shortcut.action != Shortcut::Action::PluginAction)
        return actionLabel(shortcut.action);
    return m_plugins ? m_plugins->actionLabel(shortcut.pluginAction) : shortcut.pluginAction;
}

QString ShortcutController::actionLabel(Shortcut::Action action)
{
    switch (action) {
    case Shortcut::Action::Cut: return tr("CUT");
    case Shortcut::Action::QuickPlay: return tr("Quick Play");
    case Shortcut::Action::Transition: return tr("Transição");
    case Shortcut::Action::PreviewInput: return tr("Input no preview");
    case Shortcut::Action::CutInput: return tr("Input direto no ar");
    case Shortcut::Action::TakeInput: return tr("Input ao ar com Quick Play");
    case Shortcut::Action::OverlayToggle: return tr("Overlay liga/desliga");
    case Shortcut::Action::NextItem: return tr("Próximo item ou página");
    case Shortcut::Action::PreviousItem: return tr("Item ou página anterior");
    case Shortcut::Action::FirstItem: return tr("Reiniciar (primeiro item ou página)");
    case Shortcut::Action::FadeToBlack: return tr("FTB (tela preta)");
    case Shortcut::Action::ToggleRecording: return tr("Gravar / parar");
    case Shortcut::Action::ToggleStreaming: return tr("Transmitir / encerrar");
    case Shortcut::Action::ShowShortcuts: return tr("Mostrar os atalhos");
    case Shortcut::Action::PluginAction: return tr("Ação de plugin");
    case Shortcut::Action::SaveReplay: return tr("Salvar replay");
    case Shortcut::Action::ToggleMultiCorder: return tr("Ligar/desligar MultiCorder");
    }
    return {};
}

QString ShortcutController::targetText(const Shortcut &shortcut) const
{
    if (shortcut.input != NoInput)
        return m_inputs->label(shortcut.input);
    switch (shortcut.action) {
    case Shortcut::Action::PreviewInput:
    case Shortcut::Action::CutInput:
    case Shortcut::Action::TakeInput: return tr("%1º input da grade").arg(shortcut.number);
    case Shortcut::Action::OverlayToggle: return tr("Overlay %1, com o input do preview").arg(shortcut.number);
    case Shortcut::Action::Transition: return shortcut.transition;
    case Shortcut::Action::Cut:
    case Shortcut::Action::QuickPlay: return tr("Input do preview");
    case Shortcut::Action::NextItem:
    case Shortcut::Action::PreviousItem:
    case Shortcut::Action::FirstItem:
    case Shortcut::Action::PluginAction: return tr("Input no ar");
    default: return QStringLiteral("—");
    }
}

QList<Shortcut> ShortcutController::all() const
{
    return m_preset + m_global;
}

void ShortcutController::saveGlobal()
{
    m_settings->setValue(GlobalKey, Shortcut::toList(m_global));
}

} // namespace fourclip
