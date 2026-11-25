#include "PackageDigest.h"

#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>

namespace fourclip::plugin::packages::PackageDigest {

namespace {

std::optional<QByteArray> hashFile(const QString &path)
{
    QFile file(path);
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!file.open(QIODevice::ReadOnly) || !hash.addData(&file))
        return std::nullopt;
    return hash.result();
}

const QLatin1StringView FinderMetadata(".DS_Store");

} // namespace

bool covers(const QString &path)
{
    return path != SignatureFile && path.section(QLatin1Char('/'), -1) != FinderMetadata;
}

QByteArray fileHash(const QByteArray &data)
{
    return QCryptographicHash::hash(data, QCryptographicHash::Sha256);
}

QByteArray compute(const QMap<QString, QByteArray> &fileHashes)
{
    QMap<QByteArray, QByteArray> byUtf8Path;
    for (auto it = fileHashes.constBegin(); it != fileHashes.constEnd(); ++it) {
        if (covers(it.key()))
            byUtf8Path.insert(it.key().toUtf8(), it.value().toHex());
    }
    QCryptographicHash hash(QCryptographicHash::Sha256);
    for (auto it = byUtf8Path.constBegin(); it != byUtf8Path.constEnd(); ++it) {
        hash.addData(it.key() + '\n');
        hash.addData(it.value() + '\n');
    }
    return hash.result();
}

std::optional<QMap<QString, QByteArray>> hashDirectory(const QString &directory)
{
    const QDir root(directory);
    QMap<QString, QByteArray> hashes;
    QDirIterator it(directory, QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QFileInfo info = it.nextFileInfo();
        if (info.isSymLink() || (!info.isDir() && !info.isFile()))
            return std::nullopt;
        const QString path = root.relativeFilePath(info.filePath());
        if (info.isDir() || !covers(path))
            continue;
        const std::optional<QByteArray> hash = hashFile(info.filePath());
        if (!hash)
            return std::nullopt;
        hashes.insert(path, *hash);
    }
    return hashes;
}

} // namespace fourclip::plugin::packages::PackageDigest
