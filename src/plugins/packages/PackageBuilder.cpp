#include "PackageBuilder.h"

#include "PackageDigest.h"
#include "PackageManifestParser.h"
#include "PackageSignature.h"
#include "PackageText.h"
#include "PluginPackage.h"
#include "ZipWriter.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>

namespace fourclip::plugin::packages {

namespace {

constexpr quint32 ExecutableMode = 0100755;
constexpr quint32 DataMode = 0100644;

} // namespace

void PackageBuilder::addFile(const QString &path, const QByteArray &data)
{
    if (PackageDigest::covers(path))
        m_files.insert(path, data);
}

QString PackageBuilder::addDirectory(const QString &directory)
{
    const QDir root(directory);
    QDirIterator it(directory, QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QFileInfo info = it.nextFileInfo();
        if (info.isSymLink())
            return PackageText::tr("Links simbólicos não entram no pacote: %1").arg(info.filePath());
        QFile file(info.filePath());
        if (info.isFile() && !file.open(QIODevice::ReadOnly))
            return PackageText::tr("Não foi possível ler %1.").arg(info.filePath());
        if (info.isFile())
            addFile(root.relativeFilePath(info.filePath()), file.readAll());
    }
    return {};
}

void PackageBuilder::setSigner(const Ed25519Signer &signer, const QString &keyId)
{
    m_signer = signer;
    m_keyId = keyId;
}

PackageBuilder::Result PackageBuilder::build() const
{
    const PackageManifestParser::Result parsed = PackageManifestParser::parse(m_files.value(PluginPackage::ManifestFile));
    if (!parsed.manifest)
        return {{}, parsed.error};
    const QStringList executables = parsed.manifest->platforms.values();
    ZipWriter zip;
    QMap<QString, QByteArray> hashes;
    for (auto it = m_files.constBegin(); it != m_files.constEnd(); ++it) {
        const bool isExecutable = executables.contains(it.key());
        zip.addFile(it.key(), it.value(), {ZipEntry::Method::Deflated, isExecutable ? ExecutableMode : DataMode});
        hashes.insert(it.key(), PackageDigest::fileHash(it.value()));
    }
    const QString missing = missingExecutable(executables);
    if (!missing.isEmpty())
        return {{}, PackageText::tr("O executável %1 não está na pasta do plugin.").arg(missing)};
    const QByteArray signature = signatureFor(PackageDigest::compute(hashes));
    if (m_signer && signature.isEmpty())
        return {{}, PackageText::tr("Não foi possível assinar o pacote: a chave é inválida.")};
    if (!signature.isEmpty())
        zip.addFile(PackageDigest::SignatureFile, signature, {ZipEntry::Method::Stored, DataMode});
    return {zip.toByteArray(), {}};
}

QString PackageBuilder::missingExecutable(const QStringList &executables) const
{
    for (const QString &executable : executables) {
        if (!m_files.contains(executable))
            return executable;
    }
    return {};
}

QByteArray PackageBuilder::signatureFor(const QByteArray &digest) const
{
    if (!m_signer || !m_signer->isValid() || m_keyId.isEmpty())
        return {};
    const QByteArray raw = m_signer->sign(digest);
    return raw.isEmpty() ? QByteArray() : PackageSignature {m_keyId, raw}.toJson();
}

} // namespace fourclip::plugin::packages
