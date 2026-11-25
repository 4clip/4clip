#include "ZipReader.h"

#include "PackageText.h"
#include "ZipCentralDirectory.h"
#include "ZipCodec.h"
#include "ZipFormat.h"

namespace fourclip::plugin::packages {

using namespace ZipFormat;

ZipReader::ZipReader(const ZipLimits &limits)
    : m_limits(limits)
{
}

bool ZipReader::open(const QString &path)
{
    m_entries.clear();
    m_file.close();
    m_file.setFileName(path);
    if (!m_file.open(QIODevice::ReadOnly)) {
        m_error = PackageText::tr("Não foi possível abrir o arquivo %1.").arg(path);
        return false;
    }
    ZipCentralDirectory directory(m_limits);
    if (!directory.read(m_file)) {
        m_error = directory.errorString();
        return false;
    }
    m_entries = directory.entries();
    m_directoryOffset = directory.offset();
    return true;
}

std::optional<ZipEntry> ZipReader::find(const QString &name) const
{
    for (const ZipEntry &entry : m_entries) {
        if (entry.name == name)
            return entry;
    }
    return std::nullopt;
}

std::optional<QByteArray> ZipReader::read(const ZipEntry &entry)
{
    const std::optional<qint64> offset = dataOffset(entry);
    if (!offset)
        return std::nullopt;
    if (!m_file.seek(*offset))
        return fail(PackageText::tr("Não foi possível ler o pacote."));
    const QByteArray raw = m_file.read(entry.compressedSize);
    if (raw.size() != entry.compressedSize)
        return fail(PackageText::tr("O pacote está incompleto."));
    return decode(entry, raw);
}

// O cabeçalho local precisa repetir o nome do diretório central: um zip com nomes diferentes
// nos dois lugares seria lido de um jeito por nós e de outro por outras ferramentas.
std::optional<qint64> ZipReader::dataOffset(const ZipEntry &entry)
{
    if (!m_file.seek(entry.localHeaderOffset))
        return fail(PackageText::tr("Não foi possível ler o pacote."));
    const QByteArray header = m_file.read(LocalHeaderSize);
    if (header.size() != LocalHeaderSize || u32(header, 0) != LocalHeaderSignature
        || (u16(header, 6) & FlagEncrypted))
        return fail(PackageText::tr("O pacote está corrompido."));
    const qint64 nameSize = u16(header, 26);
    const qint64 start = entry.localHeaderOffset + LocalHeaderSize + nameSize + u16(header, 28);
    if (QString::fromUtf8(m_file.read(nameSize)) != entry.name || start + entry.compressedSize > m_directoryOffset)
        return fail(PackageText::tr("O pacote está corrompido."));
    return start;
}

std::optional<QByteArray> ZipReader::decode(const ZipEntry &entry, const QByteArray &raw)
{
    std::optional<QByteArray> data = raw;
    if (entry.method == ZipEntry::Method::Deflated)
        data = ZipCodec::inflateRaw(raw, entry.size);
    if (!data || data->size() != entry.size)
        return fail(PackageText::tr("O arquivo %1 do pacote está corrompido.").arg(entry.name));
    if (ZipCodec::crc32(*data) != entry.crc32)
        return fail(PackageText::tr("O arquivo %1 do pacote está corrompido.").arg(entry.name));
    return data;
}

std::nullopt_t ZipReader::fail(const QString &message)
{
    m_error = message;
    return std::nullopt;
}

} // namespace fourclip::plugin::packages
