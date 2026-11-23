#include "PluginRegistry.h"

#include "InputModel.h"
#include "Logging.h"
#include "PluginInput.h"

#include <QSettings>
#include <QTimer>

#include <algorithm>

namespace take {

namespace {

QString activeKey(const QString &pluginId)
{
    return QStringLiteral("plugins/%1/active").arg(pluginId);
}

QVariantList actionsOf(const PluginContext &context, const QStringList &ids)
{
    QVariantList result;
    for (const QString &id : ids) {
        const auto it = std::find_if(context.actions().cbegin(), context.actions().cend(),
                                     [&](const plugin::Action &action) { return action.id == id; });
        if (it != context.actions().cend())
            result.append(QVariantMap{{QStringLiteral("id"), it->id},
                                      {QStringLiteral("label"), it->label},
                                      {QStringLiteral("icon"), it->icon}});
    }
    return result;
}

} // namespace

PluginRegistry::PluginRegistry(QSettings *settings, PluginContext::Services services, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
    , m_services(std::move(services))
    , m_drafts([this](const QString &pluginId) { return draftTarget(pluginId); })
{
    Q_ASSERT(settings && m_services.inputs);
    m_services.registrationChanged = [this] { emit changed(); };
    m_services.publish = [this](const QString &pluginId, const QString &event, const QJsonObject &data) {
        return publishFromPlugin(pluginId, event, data);
    };
    m_services.stateChanged = [this] { emit apiStatesChanged(); };
    m_services.draftFrame = [this](const QString &pluginId, int draft, const QString &imageFile) {
        m_drafts.deliver(pluginId, draft, imageFile);
    };
    watchInputs();
}

PluginRegistry::~PluginRegistry()
{
    for (Entry &entry : m_entries) {
        if (entry.active)
            entry.plugin->deactivate();
    }
}

void PluginRegistry::add(std::unique_ptr<plugin::TakePlugin> plugin)
{
    add(std::move(plugin), Source{});
}

void PluginRegistry::add(std::unique_ptr<plugin::TakePlugin> plugin, const Source &source)
{
    Entry entry;
    entry.manifest = plugin->manifest();
    entry.plugin = std::move(plugin);
    entry.origin = source.origin;
    entry.sourceProblem = source.problem;
    if (entry.manifest.apiVersion != plugin::ApiVersion)
        entry.apiProblem = tr("Feito para outra versão do Take (API %1).").arg(entry.manifest.apiVersion);
    if (contains(entry.manifest.id))
        qCWarning(lcApp) << "Plugin com id repetido (fica o primeiro):" << entry.manifest.id;
    m_entries.push_back(std::move(entry));
    emit changed();
}

bool PluginRegistry::remove(const QString &pluginId)
{
    const auto it = std::find_if(m_entries.begin(), m_entries.end(),
                                 [&](const Entry &entry) { return entry.manifest.id == pluginId; });
    if (it == m_entries.end())
        return false;
    if (it->active)
        stop(*it);
    m_entries.erase(it);
    qCInfo(lcApp) << "Plugin retirado:" << pluginId;
    emit changed();
    return true;
}

bool PluginRegistry::isActive(const QString &pluginId) const
{
    const Entry *entry = find(pluginId);
    return entry && entry->active;
}

void PluginRegistry::setProblem(const QString &pluginId, const QString &problem)
{
    Entry *entry = find(pluginId);
    if (!entry || entry->sourceProblem == problem)
        return;
    entry->sourceProblem = problem;
    if (entry->active && !entry->problem().isEmpty())
        stop(*entry);
    else if (!entry->active && wasActive(*entry))
        start(*entry);
    emit changed();
}

void PluginRegistry::activateSaved()
{
    for (Entry &entry : m_entries) {
        if (!entry.active && wasActive(entry))
            start(entry);
    }
    emit changed();
}

QVariantList PluginRegistry::plugins() const
{
    QVariantList result;
    for (const Entry &entry : m_entries)
        result.append(describe(entry));
    return result;
}

QVariantList PluginRegistry::inputTypes() const
{
    QVariantList result;
    for (const Entry &entry : m_entries) {
        if (!entry.active)
            continue;
        for (const plugin::InputType &type : entry.context->inputTypes()) {
            result.append(QVariantMap{{QStringLiteral("plugin"), entry.manifest.id},
                                      {QStringLiteral("pluginName"), entry.manifest.name},
                                      {QStringLiteral("typeId"), type.typeId},
                                      {QStringLiteral("name"), type.name},
                                      {QStringLiteral("category"), type.category},
                                      {QStringLiteral("hint"), type.hint},
                                      {QStringLiteral("formQml"), type.formQml},
                                      {QStringLiteral("draftControlsQml"), type.draftControlsQml}});
        }
    }
    return result;
}

QVariantList PluginRegistry::windows() const
{
    QVariantList result;
    for (const Entry &entry : m_entries) {
        if (entry.active && !entry.context->window().isEmpty())
            result.append(QVariantMap{{QStringLiteral("plugin"), entry.manifest.id},
                                      {QStringLiteral("url"), entry.context->window()}});
    }
    return result;
}

void PluginRegistry::activate(const QString &pluginId)
{
    Entry *entry = find(pluginId);
    if (!entry || entry->active)
        return;
    start(*entry);
    saveActive(*entry);
    emit changed();
}

void PluginRegistry::deactivate(const QString &pluginId)
{
    Entry *entry = find(pluginId);
    if (!entry || !entry->active)
        return;
    stop(*entry);
    saveActive(*entry);
    emit changed();
}

QObject *PluginRegistry::controller(const QString &pluginId) const
{
    const Entry *entry = find(pluginId);
    return entry && entry->active ? entry->context->controller() : nullptr;
}

QVariantMap PluginRegistry::inputInfo(int inputId) const
{
    const Input *input = m_services.inputs->find(inputId);
    if (!input || input->kind != InputKind::Plugin)
        return {};
    QVariantMap info{{QStringLiteral("plugin"), PluginInput::pluginOf(*input)},
                     {QStringLiteral("typeId"), PluginInput::typeOf(*input)},
                     {QStringLiteral("active"), false}};
    const Entry *entry = ownerOf(inputId);
    const plugin::InputType *type = entry ? entry->context->typeOf(inputId) : nullptr;
    if (!type)
        return info;
    info.insert(QStringLiteral("active"), true);
    info.insert(QStringLiteral("pluginName"), entry->manifest.name);
    info.insert(QStringLiteral("name"), type->name);
    info.insert(QStringLiteral("tabQml"), type->tabQml);
    info.insert(QStringLiteral("cardActions"), actionsOf(*entry->context, type->cardActions));
    info.insert(QStringLiteral("rundownCues"), type->rundownCuesQuery);
    return info;
}

QVariantMap PluginRegistry::newDraft(const QString &pluginId, const QString &typeId) const
{
    int sequence = 1;
    for (const Input &input : m_services.inputs->inputs()) {
        if (PluginInput::isPlugin(input, pluginId) && PluginInput::typeOf(input) == typeId)
            ++sequence;
    }
    const Entry *entry = find(pluginId);
    if (!entry || !entry->active)
        return {};
    const auto &types = entry->context->inputTypes();
    const auto type = std::find_if(types.cbegin(), types.cend(),
                                   [&](const plugin::InputType &candidate) { return candidate.typeId == typeId; });
    if (type == types.cend())
        return {};
    return {{QStringLiteral("kind"), int(InputKind::Plugin)},
            {QStringLiteral("name"), QStringLiteral("%1 %2").arg(type->name).arg(sequence)},
            {QStringLiteral("settings"), PluginInput::settingsFor(pluginId, typeId)},
            {QStringLiteral("sourceLabel"), QStringLiteral("%1 · %2").arg(type->name, entry->manifest.name)}};
}

bool PluginRegistry::run(const QString &actionId, int inputId)
{
    return runAction(actionId, m_services.inputs->contains(inputId) ? inputId : NoInput);
}

void PluginRegistry::retranslate()
{
    for (Entry &entry : m_entries) {
        entry.manifest = entry.plugin->manifest();
        if (!entry.active)
            continue;
        entry.context->setEvents(entry.manifest.events);
        entry.context->setPermissions(entry.manifest.permissions);
        entry.plugin->retranslate();
    }
    emit changed();
}

QList<PluginRegistry::DeclaredEvent> PluginRegistry::events() const
{
    QList<DeclaredEvent> result;
    for (const Entry &entry : m_entries) {
        if (!entry.active)
            continue;
        for (const plugin::Event &event : entry.context->events()) {
            if (ownerOfEvent(event.name) == &entry)
                result.append({entry.manifest.id, entry.manifest.name, event});
        }
    }
    return result;
}

QList<PluginActions::Info> PluginRegistry::actionList() const
{
    QList<Info> result;
    for (const Entry &entry : m_entries) {
        if (!entry.active)
            continue;
        for (const plugin::Action &action : entry.context->actions()) {
            if (action.parameters.isEmpty())
                result.append({action.id, action.label});
        }
    }
    return result;
}

QString PluginRegistry::actionLabel(const QString &actionId) const
{
    for (const Info &info : actionList()) {
        if (info.id == actionId)
            return info.label;
    }
    return actionId;
}

bool PluginRegistry::runAction(const QString &actionId, InputId input)
{
    return runActionWith(actionId, input, {});
}

bool PluginRegistry::runActionWith(const QString &actionId, InputId input, const QVariantMap &params)
{
    const Entry *entry = ownerOfAction(actionId);
    if (!entry || (input != NoInput && !entry->context->owns(input)))
        return false;
    qCInfo(lcSwitcher) << "Ação de plugin" << actionId << "input" << input << "parâmetros" << params.keys();
    if (params.isEmpty())
        return entry->plugin->runAction(actionId, input);
    return entry->plugin->runActionWith(actionId, input, params);
}

std::optional<QVariantMap> PluginRegistry::query(const QString &queryId, const QVariantMap &params)
{
    for (Entry &entry : m_entries) {
        if (!entry.active)
            continue;
        if (std::optional<QVariantMap> answer = entry.plugin->query(queryId, params))
            return answer;
    }
    return std::nullopt;
}

std::optional<plugin::Action> PluginRegistry::action(const QString &actionId) const
{
    const Entry *entry = ownerOfAction(actionId);
    if (!entry)
        return std::nullopt;
    for (const plugin::Action &each : entry->context->actions()) {
        if (each.id == actionId)
            return each;
    }
    return std::nullopt;
}

QJsonObject PluginRegistry::apiStates() const
{
    QJsonObject result;
    for (const Entry &entry : m_entries) {
        if (!entry.active)
            continue;
        const QHash<QString, QJsonObject> &states = entry.context->states();
        for (auto it = states.cbegin(); it != states.cend(); ++it) {
            if (!result.contains(it.key()))
                result.insert(it.key(), it.value());
        }
    }
    return result;
}

bool PluginRegistry::step(InputId input, int delta)
{
    for (const Entry &entry : m_entries) {
        if (!entry.active)
            continue;
        const InputId target = input != NoInput ? input : entry.context->inputsOnAir().value(0, NoInput);
        const plugin::InputType *type = entry.context->typeOf(target);
        if (!type)
            continue;
        const QString action = delta > 0 ? type->nextAction : type->previousAction;
        return !action.isEmpty() && entry.plugin->runAction(action, target);
    }
    return false;
}

PluginRegistry::Entry *PluginRegistry::find(const QString &pluginId)
{
    const auto it = std::find_if(m_entries.begin(), m_entries.end(),
                                 [&](const Entry &entry) { return entry.manifest.id == pluginId; });
    return it != m_entries.end() ? &*it : nullptr;
}

const PluginRegistry::Entry *PluginRegistry::find(const QString &pluginId) const
{
    return const_cast<PluginRegistry *>(this)->find(pluginId);
}

PluginDraftRequests::Target PluginRegistry::draftTarget(const QString &pluginId) const
{
    const Entry *entry = find(pluginId);
    if (!entry || !entry->active)
        return {};
    return {entry->plugin.get(), entry->context.get()};
}

const PluginRegistry::Entry *PluginRegistry::ownerOf(InputId input) const
{
    for (const Entry &entry : m_entries) {
        if (entry.active && entry.context->owns(input))
            return &entry;
    }
    return nullptr;
}

const PluginRegistry::Entry *PluginRegistry::ownerOfAction(const QString &actionId) const
{
    for (const Entry &entry : m_entries) {
        if (!entry.active)
            continue;
        const auto &actions = entry.context->actions();
        if (std::any_of(actions.cbegin(), actions.cend(), [&](const plugin::Action &a) { return a.id == actionId; }))
            return &entry;
    }
    return nullptr;
}

const PluginRegistry::Entry *PluginRegistry::ownerOfEvent(const QString &event) const
{
    for (const Entry &entry : m_entries) {
        if (!entry.active)
            continue;
        const auto &events = entry.context->events();
        if (std::any_of(events.cbegin(), events.cend(), [&](const plugin::Event &e) { return e.name == event; }))
            return &entry;
    }
    return nullptr;
}

// O contexto já conferiu nome declarado e JSON; aqui, que o plugin está ativo e é o dono do nome.
bool PluginRegistry::publishFromPlugin(const QString &pluginId, const QString &event, const QJsonObject &data)
{
    const Entry *owner = ownerOfEvent(event);
    if (!owner || owner->manifest.id != pluginId) {
        qCWarning(lcApp) << "Evento de plugin recusado:" << pluginId << event << "(inativo ou de outro plugin)";
        return false;
    }
    qCDebug(lcApp) << "Evento de plugin:" << event;
    emit eventPublished(event, data);
    return true;
}

void PluginRegistry::start(Entry &entry)
{
    if (!entry.problem().isEmpty())
        return;
    entry.context = std::make_unique<PluginContext>(entry.manifest.id, m_services);
    entry.context->setEvents(entry.manifest.events);
        entry.context->setPermissions(entry.manifest.permissions);
    entry.plugin->activate(*entry.context);
    entry.active = true;
    qCInfo(lcApp) << "Plugin ativado:" << entry.manifest.id << entry.manifest.version;
    entry.plugin->inputsChanged();
}

void PluginRegistry::stop(Entry &entry)
{
    const std::function<void()> draftEnded = m_drafts.forgetPlugin(entry.manifest.id);
    entry.plugin->deactivate();
    const bool hadState = !entry.context->states().isEmpty();
    entry.context->clearRegistrations();
    entry.active = false;
    qCInfo(lcApp) << "Plugin desativado:" << entry.manifest.id;
    if (hadState)
        emit apiStatesChanged();
    if (draftEnded)
        draftEnded(); // a prévia do "Adicionar input" reavalia sem o plugin
}

void PluginRegistry::saveActive(const Entry &entry)
{
    m_settings->setValue(activeKey(entry.manifest.id), entry.active);
}

bool PluginRegistry::wasActive(const Entry &entry) const
{
    return m_settings->value(activeKey(entry.manifest.id), false).toBool();
}

// Projeto aberto, input adicionado ou removido: os plugins são avisados uma vez só, depois
// que o modelo assentou.
void PluginRegistry::watchInputs()
{
    InputModel *inputs = m_services.inputs;
    connect(inputs, &QAbstractItemModel::modelReset, this, &PluginRegistry::scheduleInputsChanged);
    connect(inputs, &QAbstractItemModel::rowsInserted, this, &PluginRegistry::scheduleInputsChanged);
    connect(inputs, &QAbstractItemModel::rowsRemoved, this, &PluginRegistry::scheduleInputsChanged);
}

void PluginRegistry::scheduleInputsChanged()
{
    if (m_notifyPending)
        return;
    m_notifyPending = true;
    QTimer::singleShot(0, this, &PluginRegistry::notifyInputsChanged);
}

void PluginRegistry::notifyInputsChanged()
{
    m_notifyPending = false;
    for (Entry &entry : m_entries) {
        if (entry.active)
            entry.plugin->inputsChanged();
    }
}

QVariantMap PluginRegistry::describe(const Entry &entry)
{
    const plugin::Manifest &manifest = entry.manifest;
    return {{QStringLiteral("id"), manifest.id},
            {QStringLiteral("name"), manifest.name},
            {QStringLiteral("version"), manifest.version},
            {QStringLiteral("vendor"), manifest.vendor},
            {QStringLiteral("description"), manifest.description},
            {QStringLiteral("permissions"), manifest.permissions},
            {QStringLiteral("active"), entry.active},
            {QStringLiteral("settingsPage"), entry.active ? entry.context->settingsPage() : QUrl()},
            {QStringLiteral("problem"), entry.problem()},
            {QStringLiteral("external"), entry.origin == Origin::External}};
}

} // namespace take
