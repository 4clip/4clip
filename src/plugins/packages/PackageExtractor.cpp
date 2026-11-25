#include "PackageExtractor.h"

#include "PackageDigest.h"
#include "PackageText.h"
#include "PluginPackage.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

namespace fourclip::plugin::packages {

namespace {

constexpr QFileDevice::Permissions ExecutablePermissions =
    QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner;
constexpr QFileDevice::Permissions DataPermissions = QFileDevice::ReadOwner | QFileDevice::WriteOwner;

} // namespace

PackageExtractor::PackageExtractor(const PluginPackage &package, const QString &root)
    : m_package(package)
    , m_root(root)
{
}

QString PackageExtractor::extract(const PluginPackage &package, const QString &directory)
{
    const QString root = QFileInfo(directory).canonicalFilePath();
    if (root.isEmpty() || !QDir(root).isEmpty())
        return PackageText::tr("Não foi possível preparar a pasta de instalação.");
    return PackageExtractor(package, root).run();
}

QString PackageExtractor::run()
{
    const QStringList paths = m_package.fileHashes().keys();
    for (const QString &path : paths) {
        const std::optional<QByteArray> data = m_package.readFile(path);
        if (!data)
            return PackageText::tr("O pacote mudou durante a instalação. Tente de novo.");
        const QString error = writeFile(path, *data);
        if (!error.isEmpty())
            return error;
    }
    const std::optional<QByteArray> signature = m_package.signatureFile();
    return signature ? writeFile(PackageDigest::SignatureFile, *signature) : QString();
}

QString PackageExtractor::writeFile(const QString &path, const QByteArray &data)
{
    const QString target = targetFor(path);
    if (target.isEmpty())
        return PackageText::tr("O pacote tenta gravar fora da pasta do plugin: %1").arg(path);
    QFile file(target);
    if (!file.open(QIODevice::WriteOnly | QIODevice::NewOnly) || file.write(data) != data.size())
        return PackageText::tr("Não foi possível gravar %1.").arg(path);
    const bool isExecutable = m_package.manifest().platforms.values().contains(path);
    file.setPermissions(isExecutable ? ExecutablePermissions : DataPermissions);
    return {};
}

// Caminho absoluto dentro da raiz, com a pasta-mãe criada; vazio se sairia da raiz (as entradas
// já foram validadas pelo ZipReader, esta é a segunda barreira).
QString PackageExtractor::targetFor(const QString &path) const
{
    const QString target = QDir::cleanPath(m_root + QLatin1Char('/') + path);
    const QString prefix = m_root + QLatin1Char('/');
    if (!target.startsWith(prefix))
        return {};
    const QString parent = QFileInfo(target).absolutePath();
    if (!QDir().mkpath(parent))
        return {};
    const QString canonicalParent = QFileInfo(parent).canonicalFilePath();
    if (canonicalParent != m_root && !(canonicalParent + QLatin1Char('/')).startsWith(prefix))
        return {};
    return target;
}

} // namespace fourclip::plugin::packages
