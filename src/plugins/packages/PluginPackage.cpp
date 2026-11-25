#include "PluginPackage.h"

#include "PackageDigest.h"
#include "PackageManifestParser.h"
#include "PackageSignature.h"
#include "PackageText.h"
#include "PackagesLogging.h"
#include "ZipReader.h"

namespace fourclip::plugin::packages {

PluginPackage::PluginPackage(const ZipLimits &limits)
    : m_reader(std::make_unique<ZipReader>(limits))
{
}

PluginPackage::PluginPackage(PluginPackage &&) noexcept = default;
PluginPackage &PluginPackage::operator=(PluginPackage &&) noexcept = default;
PluginPackage::~PluginPackage() = default;

PluginPackage PluginPackage::open(const QString &path, const SignatureVerifier &verifier,
                                  const PackageOpenOptions &options)
{
    PluginPackage package(options.limits);
    if (!package.m_reader->open(path)) {
        package.fail(package.m_reader->errorString());
        return package;
    }
    if (package.readEntries() && package.readManifest(options.platform)) {
        package.m_digest = PackageDigest::compute(package.m_fileHashes);
        package.m_signature = SignatureStatus::check(package.m_signatureFile, package.m_digest, verifier);
    }
    if (!package.isValid())
        qCInfo(lcPluginPackages) << "pacote recusado:" << path << package.m_error;
    return package;
}

std::optional<QByteArray> PluginPackage::readFile(const QString &path) const
{
    const std::optional<ZipEntry> entry = m_reader->find(path);
    if (!entry || !m_fileHashes.contains(path))
        return std::nullopt;
    std::optional<QByteArray> data = m_reader->read(*entry);
    if (!data || PackageDigest::fileHash(*data) != m_fileHashes.value(path))
        return std::nullopt;
    return data;
}

bool PluginPackage::readEntries()
{
    for (const ZipEntry &entry : m_reader->entries()) {
        if (!entry.isDirectory() && !readEntry(entry))
            return false;
    }
    return true;
}

bool PluginPackage::readEntry(const ZipEntry &entry)
{
    const bool isSignature = entry.name == PackageDigest::SignatureFile;
    if (!isSignature && !PackageDigest::covers(entry.name))
        return true;
    if (isSignature && entry.size > PackageSignature::MaxFileSize)
        return fail(PackageText::tr("A assinatura do pacote está mal formada."));
    const std::optional<QByteArray> data = m_reader->read(entry);
    if (!data)
        return fail(m_reader->errorString());
    if (isSignature)
        m_signatureFile = data;
    else
        m_fileHashes.insert(entry.name, PackageDigest::fileHash(*data));
    if (entry.name == ManifestFile)
        m_manifestJson = *data;
    return true;
}

bool PluginPackage::readManifest(const QString &platform)
{
    if (!m_fileHashes.contains(ManifestFile) || m_manifestJson.size() > MaxManifestSize)
        return fail(PackageText::tr("O pacote não tem um plugin.json válido."));
    const PackageManifestParser::Result parsed = PackageManifestParser::parse(m_manifestJson);
    if (!parsed.manifest)
        return fail(parsed.error);
    m_manifest = *parsed.manifest;
    m_executable = m_manifest.executableFor(platform);
    if (platform.isEmpty() || m_executable.isEmpty())
        return fail(PackageText::tr("O plugin não tem versão para esta plataforma (%1).").arg(platform));
    if (!m_fileHashes.contains(m_executable))
        return fail(PackageText::tr("O executável %1 não está no pacote.").arg(m_executable));
    return true;
}

bool PluginPackage::fail(const QString &message)
{
    m_error = message;
    return false;
}

} // namespace fourclip::plugin::packages
