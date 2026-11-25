#include "ExternalPluginsController.h"

#include "ExternalPluginModel.h"
#include "ExternalPluginSet.h"
#include "ExternalPluginStatus.h"
#include "InputModel.h"
#include "Logging.h"
#include "PluginInput.h"
#include "PluginPermissions.h"
#include "PluginRegistry.h"
#include "TrustedPluginKeys.h"

#include <QMetaEnum>
#include <QSettings>
#include <QStandardPaths>

#include <algorithm>
#include <utility>

namespace fourclip {

using namespace plugin::packages;

namespace {

const QString AllowUnsignedKey = QStringLiteral("plugins/allowUnsigned");

QString stateName(const ExternalPluginStatus *status)
{
    if (!status)
        return QStringLiteral("stopped");
    const char *key = QMetaEnum::fromType<ExternalPluginStatus::State>().valueToKey(int(status->state()));
    return QString::fromLatin1(key).toLower();
}

} // namespace

ExternalPluginsController::ExternalPluginsController(Dependencies dependencies, QObject *parent)
    : QObject(parent)
    , m_settings(dependencies.settings)
    , m_registry(dependencies.registry)
    , m_inputs(dependencies.inputs)
    , m_onAir(std::move(dependencies.onAir))
    , m_installation(dependencies.root, TrustedPluginKeys::load(*dependencies.settings))
    , m_set(new ExternalPluginSet(dependencies.registry, std::move(dependencies.options), this))
    , m_model(new ExternalPluginModel(this))
{
    Q_ASSERT(m_settings && m_registry && m_inputs && m_onAir);
    connect(m_set, &ExternalPluginSet::statusChanged, this, &ExternalPluginsController::changed);
    connect(m_set, &ExternalPluginSet::logChanged, this, &ExternalPluginsController::logChanged);
    connect(m_registry, &PluginRegistry::changed, this, &ExternalPluginsController::changed); // "active"
    connect(this, &ExternalPluginsController::changed, m_model, [this] { m_model->sync(plugins()); });
}

QString ExternalPluginsController::defaultRoot()
{
    const QString custom = qEnvironmentVariable("FOURCLIP_PLUGIN_PACKAGES_DIR");
    return custom.isEmpty()
        ? QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/plugin-packages")
        : custom;
}

void ExternalPluginsController::loadInstalled()
{
    m_installed = m_installation.installed();
    for (const InstalledPlugin &plugin : std::as_const(m_installed)) {
        if (m_registry->contains(plugin.id) && !m_set->contains(plugin.id)) {
            qCWarning(lcPlugins) << "Plugin instalado com o id de um plugin do 4clip, ignorado:" << plugin.id;
            continue;
        }
        m_set->add(plugin, problemFor(plugin));
    }
    qCInfo(lcPlugins) << "Plugins instalados:" << m_installed.size() << "em" << m_installation.root();
    emit changed();
}

QString ExternalPluginsController::install(const PluginPackage &package, UnsignedPolicy policy)
{
    const QString id = package.manifest().id;
    const QString refusal = PackagePreview::refusal(package, contextFor(id, policy));
    if (!refusal.isEmpty())
        return refusal;
    const bool update = !installedVersion(id).isEmpty();
    const Activation activation = update ? Activation::KeepCurrent : Activation::ActivateNow;
    const InstallResult result = m_installation.installer().install(package, {policy, activation});
    if (!result.succeeded())
        return result.error;
    qCInfo(lcPlugins) << "Pacote instalado:" << id << package.manifest().version;
    if (update)
        scheduleVersion(id, package.manifest().version);
    else
        addNew(id);
    emit installed(package.manifest().name);
    return {};
}

QString ExternalPluginsController::installedVersion(const QString &pluginId) const
{
    const InstalledPlugin *plugin = find(pluginId);
    return plugin ? plugin->version : QString();
}

QStringList ExternalPluginsController::installedPermissions(const QString &pluginId) const
{
    const InstalledPlugin *plugin = find(pluginId);
    return plugin ? plugin->manifest.permissions : QStringList();
}

QVariantList ExternalPluginsController::plugins() const
{
    QVariantList result;
    for (const InstalledPlugin &plugin : m_installed)
        result.append(describe(plugin));
    return result;
}

bool ExternalPluginsController::allowUnsigned() const
{
    return m_settings->value(AllowUnsignedKey, false).toBool();
}

void ExternalPluginsController::setAllowUnsigned(bool allow)
{
    if (allow == allowUnsigned())
        return;
    m_settings->setValue(AllowUnsignedKey, allow);
    qCInfo(lcPlugins) << "Plugins sem assinatura:" << (allow ? "permitidos" : "recusados");
    refreshProblems();
    emit allowUnsignedChanged();
    emit changed();
}

QVariantMap ExternalPluginsController::inspectFile(const QUrl &file) const
{
    const PluginPackage package = m_installation.open(file.toLocalFile());
    return PackagePreview::toMap(package, contextFor(package.manifest().id, filePolicy()));
}

bool ExternalPluginsController::installFile(const QUrl &file, const QString &previewDigest)
{
    const PluginPackage package = m_installation.open(file.toLocalFile());
    if (package.isValid() && QString::fromLatin1(package.digest().toHex()) != previewDigest)
        return fail(tr("O arquivo mudou depois da conferência. Abra o pacote de novo para ver o que ele pede."));
    const QString error = install(package, filePolicy());
    return error.isEmpty() || fail(error);
}

bool ExternalPluginsController::uninstall(const QString &pluginId)
{
    const InstalledPlugin *plugin = find(pluginId);
    if (!plugin)
        return false;
    if (isOnAir(pluginId))
        return fail(tr("Tire do ar os inputs de %1 antes de desinstalar.").arg(plugin->manifest.name));
    if (m_set->contains(pluginId)) { // senão o id é de um plugin do 4clip: ele fica como está
        m_registry->deactivate(pluginId); // instalado de novo, começa desligado
        m_set->endProcesses(pluginId);    // no Windows, o executável aberto não pode ser apagado
        m_set->remove(pluginId);
    }
    m_pendingVersions.remove(pluginId);
    const InstallResult result = m_installation.installer().uninstall(pluginId);
    m_installed.removeIf([&](const InstalledPlugin &item) { return item.id == pluginId; });
    qCInfo(lcPlugins) << "Plugin desinstalado:" << pluginId;
    emit changed();
    return result.succeeded() || fail(result.error);
}

bool ExternalPluginsController::rollBack(const QString &pluginId)
{
    const QStringList versions = m_installation.installer().versions(pluginId);
    const qsizetype active = versions.indexOf(installedVersion(pluginId));
    if (active <= 0)
        return fail(tr("Não há versão anterior instalada."));
    scheduleVersion(pluginId, versions.at(active - 1));
    return true;
}

QStringList ExternalPluginsController::log(const QString &pluginId) const
{
    const ExternalPluginStatus *status = m_set->status(pluginId);
    return status ? status->log() : QStringList();
}

void ExternalPluginsController::applyPendingVersions()
{
    const QStringList ids = m_pendingVersions.keys();
    for (const QString &id : ids) {
        if (!isOnAir(id))
            applyVersion(id, m_pendingVersions.take(id));
    }
}

void ExternalPluginsController::retranslate()
{
    m_installed = m_installation.installed();
    refreshProblems();
    emit changed();
}

PackagePreview::Context ExternalPluginsController::contextFor(const QString &pluginId, UnsignedPolicy policy) const
{
    return {installedVersion(pluginId), policy, isShadowed(pluginId)};
}

// O registro tem um plugin com esse id que não veio de um pacote: é um plugin do 4clip.
bool ExternalPluginsController::isShadowed(const QString &pluginId) const
{
    return m_registry->contains(pluginId) && !m_set->contains(pluginId);
}

UnsignedPolicy ExternalPluginsController::filePolicy() const
{
    return allowUnsigned() ? UnsignedPolicy::AllowForDeveloper : UnsignedPolicy::Refuse;
}

QString ExternalPluginsController::problemFor(const InstalledPlugin &installed) const
{
    if (isShadowed(installed.id))
        return tr("O 4clip já tem um plugin com o id %1.").arg(installed.id);
    if (!installed.problem.isEmpty())
        return installed.problem;
    if (!installed.isSigned && !allowUnsigned())
        return tr("Plugin sem assinatura da loja. Ative a opção de desenvolvedor para usar.");
    return {};
}

void ExternalPluginsController::addNew(const QString &pluginId)
{
    const InstalledPlugin plugin = m_installation.installed(pluginId);
    m_installed.append(plugin);
    m_set->add(plugin, problemFor(plugin));
    m_registry->activate(pluginId); // quem instala quer usar: o operador já viu as permissões
    emit changed();
}

void ExternalPluginsController::scheduleVersion(const QString &pluginId, const QString &version)
{
    m_pendingVersions.insert(pluginId, version);
    qCInfo(lcPlugins) << "Versão" << version << "de" << pluginId << "entra quando o plugin sair do ar";
    applyPendingVersions();
    emit changed();
}

bool ExternalPluginsController::applyVersion(const QString &pluginId, const QString &version)
{
    const InstallResult result = m_installation.installer().activate(pluginId, version);
    if (!result.succeeded())
        return fail(result.error);
    const InstalledPlugin plugin = m_installation.installed(pluginId);
    for (InstalledPlugin &item : m_installed) {
        if (item.id == pluginId)
            item = plugin;
    }
    m_set->replace(plugin, problemFor(plugin));
    qCInfo(lcPlugins) << "Plugin trocado de versão:" << pluginId << version;
    emit changed();
    return true;
}

bool ExternalPluginsController::isOnAir(const QString &pluginId) const
{
    const QList<InputId> onAir = m_onAir();
    return std::any_of(onAir.cbegin(), onAir.cend(), [&](InputId id) {
        const Input *input = m_inputs->find(id);
        return input && PluginInput::isPlugin(*input, pluginId);
    });
}

void ExternalPluginsController::refreshProblems()
{
    for (const InstalledPlugin &plugin : std::as_const(m_installed)) {
        if (m_set->contains(plugin.id))
            m_registry->setProblem(plugin.id, problemFor(plugin));
    }
}

bool ExternalPluginsController::fail(const QString &message)
{
    qCWarning(lcPlugins).noquote() << message;
    emit failed(message);
    return false;
}

const InstalledPlugin *ExternalPluginsController::find(const QString &pluginId) const
{
    const auto it = std::find_if(m_installed.cbegin(), m_installed.cend(),
                                 [&](const InstalledPlugin &plugin) { return plugin.id == pluginId; });
    return it != m_installed.cend() ? &*it : nullptr;
}

QVariantMap ExternalPluginsController::describe(const InstalledPlugin &installed) const
{
    const ExternalPluginStatus *status = m_set->status(installed.id);
    const QStringList versions = m_installation.installer().versions(installed.id);
    const qsizetype active = versions.indexOf(installed.version);
    return {{QStringLiteral("id"), installed.id},
            {QStringLiteral("name"), installed.manifest.name.isEmpty() ? installed.id : installed.manifest.name},
            {QStringLiteral("version"), installed.version},
            {QStringLiteral("vendor"), installed.manifest.vendor},
            {QStringLiteral("description"), installed.manifest.description},
            {QStringLiteral("permissions"), PluginPermissions::describeAll(installed.manifest.permissions)},
            {QStringLiteral("signed"), installed.isSigned},
            {QStringLiteral("keyId"), installed.keyId},
            {QStringLiteral("problem"), problemFor(installed)},
            {QStringLiteral("active"), m_registry->isActive(installed.id)},
            {QStringLiteral("state"), stateName(status)},
            {QStringLiteral("restarts"), status ? status->restarts() : 0},
            {QStringLiteral("failureReason"), status ? status->failureReason() : QString()},
            {QStringLiteral("versions"), versions},
            {QStringLiteral("previousVersion"), active > 0 ? versions.at(active - 1) : QString()},
            {QStringLiteral("pendingVersion"), m_pendingVersions.value(installed.id)}};
}

} // namespace fourclip
