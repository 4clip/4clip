#include "PackageInstaller.h"

#include "PackageExtractor.h"
#include "PackageNames.h"
#include "PackageText.h"
#include "PackagesLogging.h"
#include "PluginPackage.h"

#include <QDir>
#include <QTemporaryDir>

#include <algorithm>

namespace fourclip::plugin::packages {

namespace {

const QString StagingTemplate = QStringLiteral(".staging-XXXXXX");

} // namespace

PackageInstaller::PackageInstaller(const QString &root)
    : m_root(QDir::cleanPath(root))
{
}

InstallResult PackageInstaller::install(const PluginPackage &package, const InstallOptions &options) const
{
    const QString refusal = refusalFor(package, options.unsignedPolicy);
    if (!refusal.isEmpty())
        return {refusal, {}};
    const QString pluginDir = pluginDirectory(package.manifest().id);
    if (pluginDir.isEmpty() || !QDir().mkpath(pluginDir))
        return {PackageText::tr("Não foi possível criar a pasta do plugin."), {}};
    const InstallResult extracted = extractVersion(package, pluginDir);
    if (!extracted.succeeded())
        return extracted;
    const InstallResult recorded = record(package, pluginDir, options.activation, extracted.directory);
    if (recorded.succeeded())
        qCInfo(lcPluginPackages) << "instalado" << package.manifest().id << package.manifest().version;
    return recorded;
}

QString PackageInstaller::refusalFor(const PluginPackage &package, UnsignedPolicy policy)
{
    if (!package.isValid())
        return package.errorString();
    if (package.signature().isInvalid())
        return package.signature().reason;
    if (!package.signature().isSigned() && policy == UnsignedPolicy::Refuse)
        return PackageText::tr("Pacote sem assinatura da loja. Ative a opção de desenvolvedor para instalar.");
    return {};
}

InstallResult PackageInstaller::extractVersion(const PluginPackage &package, const QString &pluginDir) const
{
    const QString version = package.manifest().version;
    const QString versionDir = QDir(pluginDir).filePath(version);
    if (QFileInfo::exists(versionDir))
        return {PackageText::tr("A versão %1 de %2 já está instalada.").arg(version, package.manifest().name), {}};
    QTemporaryDir staging(QDir(pluginDir).filePath(StagingTemplate));
    if (!staging.isValid())
        return {PackageText::tr("Não foi possível preparar a pasta de instalação."), {}};
    const QString error = PackageExtractor::extract(package, staging.path());
    if (!error.isEmpty())
        return {error, {}};
    if (!QDir().rename(staging.path(), versionDir))
        return {PackageText::tr("Não foi possível concluir a instalação."), {}};
    staging.setAutoRemove(false);
    return {{}, versionDir};
}

InstallResult PackageInstaller::record(const PluginPackage &package, const QString &pluginDir,
                                       Activation activation, const QString &versionDir)
{
    InstallRecord installed = InstallRecord::load(pluginDir).value_or(InstallRecord {});
    const QString version = package.manifest().version;
    const SignatureStatus signature = package.signature();
    installed.versions.insert(version, {signature.isSigned(), signature.keyId, package.digest(),
                                        QDateTime::currentDateTimeUtc()});
    if (activation == Activation::ActivateNow || installed.active.isEmpty())
        installed.active = version;
    if (!installed.save(pluginDir)) {
        QDir(versionDir).removeRecursively();
        return {PackageText::tr("Não foi possível registrar a instalação."), {}};
    }
    return {{}, versionDir};
}

QStringList PackageInstaller::versions(const QString &id) const
{
    const std::optional<InstallRecord> installed = recordOf(id);
    QStringList result = installed ? installed->versions.keys() : QStringList();
    std::sort(result.begin(), result.end(),
              [](const QString &a, const QString &b) { return PackageNames::compareVersions(a, b) < 0; });
    return result;
}

QString PackageInstaller::activeVersion(const QString &id) const
{
    const std::optional<InstallRecord> installed = recordOf(id);
    return installed ? installed->active : QString();
}

InstallResult PackageInstaller::activate(const QString &id, const QString &version) const
{
    std::optional<InstallRecord> installed = recordOf(id);
    const QString versionDir = QDir(pluginDirectory(id)).filePath(version);
    if (!installed || !installed->versions.contains(version) || !QFileInfo(versionDir).isDir())
        return {PackageText::tr("A versão %1 não está instalada.").arg(version), {}};
    installed->active = version;
    if (!installed->save(pluginDirectory(id)))
        return {PackageText::tr("Não foi possível registrar a instalação."), {}};
    return {{}, versionDir};
}

InstallResult PackageInstaller::uninstall(const QString &id) const
{
    const QString pluginDir = pluginDirectory(id);
    if (pluginDir.isEmpty() || !QFileInfo(pluginDir).isDir())
        return {PackageText::tr("O plugin %1 não está instalado.").arg(id), {}};
    if (!QDir(pluginDir).removeRecursively())
        return {PackageText::tr("Não foi possível apagar todos os arquivos do plugin."), pluginDir};
    qCInfo(lcPluginPackages) << "desinstalado" << id;
    return {{}, pluginDir};
}

// Vazio para id inválido: nenhum caminho é montado com um id que poderia sair da raiz.
QString PackageInstaller::pluginDirectory(const QString &id) const
{
    return PackageNames::isValidId(id) ? QDir(m_root).filePath(id) : QString();
}

std::optional<InstallRecord> PackageInstaller::recordOf(const QString &id) const
{
    const QString pluginDir = pluginDirectory(id);
    return pluginDir.isEmpty() ? std::nullopt : InstallRecord::load(pluginDir);
}

} // namespace fourclip::plugin::packages
