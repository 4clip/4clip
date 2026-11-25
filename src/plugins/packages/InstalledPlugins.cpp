#include "InstalledPlugins.h"

#include "InstallRecord.h"
#include "PackageDigest.h"
#include "PackageManifestParser.h"
#include "PackageNames.h"
#include "PackageSignature.h"
#include "PackageText.h"
#include "PackagesLogging.h"
#include "PluginPackage.h"
#include "SignatureStatus.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

namespace fourclip::plugin::packages {

namespace {

std::optional<QByteArray> readFile(const QString &path, qint64 maxSize)
{
    QFile file(path);
    if (QFileInfo(path).isSymLink() || !file.open(QIODevice::ReadOnly) || file.size() > maxSize)
        return std::nullopt;
    return file.readAll();
}

QString tamperedText()
{
    return PackageText::tr("Os arquivos do plugin foram alterados depois da instalação.");
}

} // namespace

InstalledPlugins::InstalledPlugins(const QString &root, const SignatureVerifier &verifier, const QString &platform)
    : m_root(QDir::cleanPath(root))
    , m_verifier(verifier)
    , m_platform(platform)
{
}

QList<InstalledPlugin> InstalledPlugins::load() const
{
    QList<InstalledPlugin> plugins;
    const QStringList ids = QDir(m_root).entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (const QString &id : ids) {
        if (PackageNames::isValidId(id))
            plugins.append(load(id));
    }
    return plugins;
}

InstalledPlugin InstalledPlugins::load(const QString &id) const
{
    InstalledPlugin plugin;
    plugin.id = id;
    const QString pluginDir = QDir(m_root).filePath(id);
    const std::optional<InstallRecord> record =
        PackageNames::isValidId(id) ? InstallRecord::load(pluginDir) : std::nullopt;
    if (!record) {
        plugin.problem = PackageText::tr("A instalação do plugin está incompleta.");
        return plugin;
    }
    plugin.version = record->active;
    plugin.directory = QDir(pluginDir).filePath(plugin.version);
    plugin.isSigned = record->versions.value(plugin.version).isSigned;
    plugin.keyId = record->versions.value(plugin.version).keyId;
    plugin.problem = firstProblem(plugin, *record);
    if (!plugin.problem.isEmpty())
        qCWarning(lcPluginPackages) << "plugin instalado com problema:" << id << plugin.problem;
    return plugin;
}

QString InstalledPlugins::firstProblem(InstalledPlugin &plugin, const InstallRecord &record) const
{
    QString problem = checkManifest(plugin);
    if (problem.isEmpty())
        problem = checkFiles(plugin, record);
    if (problem.isEmpty())
        problem = checkExecutable(plugin);
    return problem;
}

QString InstalledPlugins::checkManifest(InstalledPlugin &plugin) const
{
    const auto json = readFile(QDir(plugin.directory).filePath(PluginPackage::ManifestFile),
                               PluginPackage::MaxManifestSize);
    const PackageManifestParser::Result parsed = PackageManifestParser::parse(json.value_or(QByteArray()));
    if (!parsed.manifest)
        return tamperedText();
    plugin.manifest = *parsed.manifest;
    if (plugin.manifest.id != plugin.id || plugin.manifest.version != plugin.version)
        return tamperedText();
    return {};
}

QString InstalledPlugins::checkFiles(const InstalledPlugin &plugin, const InstallRecord &record) const
{
    const auto hashes = PackageDigest::hashDirectory(plugin.directory);
    const QByteArray digest = hashes ? PackageDigest::compute(*hashes) : QByteArray();
    if (digest.isEmpty() || digest != record.versions.value(plugin.version).digest)
        return tamperedText();
    if (!plugin.isSigned)
        return {};
    const auto signatureFile = readFile(QDir(plugin.directory).filePath(PackageDigest::SignatureFile),
                                        PackageSignature::MaxFileSize);
    const SignatureStatus signature = SignatureStatus::check(signatureFile, digest, m_verifier);
    if (!signature.isSigned() || signature.keyId != plugin.keyId)
        return PackageText::tr("A assinatura do plugin não confere mais.");
    return {};
}

QString InstalledPlugins::checkExecutable(InstalledPlugin &plugin) const
{
    const QString relative = plugin.manifest.executableFor(m_platform);
    if (relative.isEmpty())
        return PackageText::tr("O plugin não tem versão para esta plataforma (%1).").arg(m_platform);
    plugin.executable = QDir(plugin.directory).filePath(relative);
    const QFileInfo info(plugin.executable);
    if (info.isSymLink() || !info.isFile() || !info.isExecutable())
        return PackageText::tr("O executável do plugin não foi encontrado ou não pode ser executado.");
    return {};
}

} // namespace fourclip::plugin::packages
