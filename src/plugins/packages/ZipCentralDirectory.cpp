#include "ZipCentralDirectory.h"

#include "ZipEntryName.h"
#include "ZipFormat.h"

#include "PackageText.h"

#include <QIODevice>

namespace fourclip::plugin::packages {

using namespace ZipFormat;

namespace {

// Teto do diretório central lido para a memória: 2000 entradas com nomes longos cabem folgado.
constexpr qint64 MaxDirectoryBytes = 16 * ZipLimits::MiB;
// O deflate nunca cresce mais que alguns bytes por bloco: um dado comprimido muito maior que o
// descompactado declarado só serve para fazer o 4clip ler (e guardar) bytes à toa.
constexpr qint64 MaxDeflateOverheadBytes = 1024;
constexpr qint64 DeflateOverheadDivisor = 64;

bool compressedSizeIsPlausible(const ZipEntry &entry)
{
    if (entry.method == ZipEntry::Method::Stored)
        return entry.compressedSize == entry.size;
    return entry.compressedSize <= entry.size + entry.size / DeflateOverheadDivisor + MaxDeflateOverheadBytes;
}

} // namespace

struct ZipCentralDirectory::Header
{
    quint16 flags = 0;
    quint16 method = 0;
    quint32 compressedSize = 0;
    quint32 size = 0;
    quint32 externalAttributes = 0;
    quint32 localOffset = 0;
    quint16 diskStart = 0;
};

ZipCentralDirectory::ZipCentralDirectory(const ZipLimits &limits)
    : m_limits(limits)
{
}

bool ZipCentralDirectory::read(QIODevice &device)
{
    m_entries.clear();
    m_seenNames.clear();
    m_totalSize = 0;
    m_size = device.size();
    QByteArray end;
    if (!locateEnd(device, end))
        return false;
    const qint64 endOffset = m_size - end.size();
    if (!readEnd(end, endOffset))
        return false;
    const int count = u16(end, 10);
    const qint64 directorySize = u32(end, 12);
    if (!device.seek(m_offset))
        return fail(PackageText::tr("Não foi possível ler o pacote."));
    const QByteArray directory = device.read(directorySize);
    if (directory.size() != directorySize)
        return fail(PackageText::tr("O pacote está incompleto."));
    return parseEntries(directory, count);
}

// O fim do diretório central fica nos últimos 22 bytes, mais um comentário opcional. Só vale a
// assinatura cujo comentário termina exatamente no fim do arquivo (evita achar uma falsa).
bool ZipCentralDirectory::locateEnd(QIODevice &device, QByteArray &end)
{
    const qint64 tail = std::min<qint64>(m_size, EndOfCentralSize + MaxCommentSize);
    if (tail < EndOfCentralSize || !device.seek(m_size - tail))
        return fail(PackageText::tr("O arquivo não é um pacote válido."));
    const QByteArray bytes = device.read(tail);
    for (qsizetype at = bytes.size() - EndOfCentralSize; at >= 0; --at) {
        if (u32(bytes, at) == EndOfCentralSignature && at + EndOfCentralSize + u16(bytes, at + 20) == bytes.size()) {
            end = bytes.mid(at);
            return true;
        }
    }
    return fail(PackageText::tr("O arquivo não é um pacote válido."));
}

bool ZipCentralDirectory::readEnd(const QByteArray &end, qint64 endOffset)
{
    const quint16 entriesHere = u16(end, 8);
    const quint16 entriesTotal = u16(end, 10);
    const quint32 directorySize = u32(end, 12);
    m_offset = u32(end, 16);
    if (u16(end, 4) != 0 || u16(end, 6) != 0 || entriesHere != entriesTotal)
        return fail(PackageText::tr("Pacotes divididos em vários arquivos não são aceitos."));
    if (entriesTotal == Zip64Marker16 || directorySize == Zip64Marker32 || m_offset == Zip64Marker32)
        return fail(PackageText::tr("O formato zip64 não é aceito em pacotes."));
    if (entriesTotal > m_limits.maxEntries)
        return fail(PackageText::tr("O pacote tem arquivos demais."));
    if (directorySize > MaxDirectoryBytes || m_offset + directorySize > endOffset)
        return fail(PackageText::tr("O pacote está corrompido."));
    return true;
}

bool ZipCentralDirectory::parseEntries(const QByteArray &directory, int count)
{
    qsizetype at = 0;
    for (int i = 0; i < count; ++i) {
        ZipEntry entry;
        if (!parseHeader(directory, at, entry))
            return false;
        m_entries.append(entry);
    }
    if (at != directory.size())
        return fail(PackageText::tr("O pacote está corrompido."));
    return true;
}

bool ZipCentralDirectory::parseHeader(const QByteArray &directory, qsizetype &at, ZipEntry &entry)
{
    if (at + CentralHeaderSize > directory.size() || u32(directory, at) != CentralHeaderSignature)
        return fail(PackageText::tr("O pacote está corrompido."));
    const qsizetype nameSize = u16(directory, at + 28);
    const qsizetype next = at + CentralHeaderSize + nameSize + u16(directory, at + 30) + u16(directory, at + 32);
    if (next > directory.size())
        return fail(PackageText::tr("O pacote está corrompido."));
    Header header;
    header.flags = u16(directory, at + 8);
    header.method = u16(directory, at + 10);
    entry.crc32 = u32(directory, at + 16);
    header.compressedSize = u32(directory, at + 20);
    header.size = u32(directory, at + 24);
    header.diskStart = u16(directory, at + 34);
    header.externalAttributes = u32(directory, at + 38);
    header.localOffset = u32(directory, at + 42);
    if (!acceptHeader(header, entry) || !acceptName(directory.mid(at + CentralHeaderSize, nameSize), entry))
        return false;
    at = next;
    return true;
}

bool ZipCentralDirectory::acceptHeader(const Header &header, ZipEntry &entry)
{
    if (header.flags & FlagEncrypted)
        return fail(PackageText::tr("Pacotes com arquivos criptografados não são aceitos."));
    if (header.method != MethodStored && header.method != MethodDeflated)
        return fail(PackageText::tr("O pacote usa uma compressão que o 4clip não conhece."));
    if (header.size == Zip64Marker32 || header.compressedSize == Zip64Marker32 || header.diskStart != 0)
        return fail(PackageText::tr("O formato zip64 não é aceito em pacotes."));
    entry.method = header.method == MethodStored ? ZipEntry::Method::Stored : ZipEntry::Method::Deflated;
    entry.compressedSize = header.compressedSize;
    entry.size = header.size;
    entry.localHeaderOffset = header.localOffset;
    entry.unixMode = header.externalAttributes >> UnixModeShift;
    const quint32 type = entry.unixMode & UnixTypeMask;
    if (type == UnixSymlink)
        return fail(PackageText::tr("Pacotes com links simbólicos não são aceitos."));
    if (type != 0 && type != UnixRegularFile && type != UnixDirectory)
        return fail(PackageText::tr("O pacote tem um arquivo de tipo especial."));
    return acceptSizes(entry);
}

bool ZipCentralDirectory::acceptSizes(const ZipEntry &entry)
{
    if (entry.size > m_limits.maxEntrySize)
        return fail(PackageText::tr("Um arquivo do pacote passa do tamanho máximo."));
    m_totalSize += entry.size;
    if (m_totalSize > m_limits.maxTotalSize)
        return fail(PackageText::tr("O pacote descompactado passa do tamanho máximo."));
    if (!compressedSizeIsPlausible(entry) || entry.localHeaderOffset + entry.compressedSize > m_offset)
        return fail(PackageText::tr("O pacote está corrompido."));
    return true;
}

bool ZipCentralDirectory::acceptName(const QByteArray &rawName, ZipEntry &entry)
{
    entry.name = QString::fromUtf8(rawName);
    if (entry.name.toUtf8() != rawName || !ZipEntryName::isSafe(entry.name))
        return fail(PackageText::tr("O pacote tem um caminho de arquivo inválido: %1").arg(entry.name));
    if (entry.isDirectory() && entry.size != 0)
        return fail(PackageText::tr("O pacote está corrompido."));
    const QString key = ZipEntryName::collisionKey(entry.name);
    if (m_seenNames.contains(key))
        return fail(PackageText::tr("O pacote tem o mesmo arquivo duas vezes: %1").arg(entry.name));
    m_seenNames.insert(key);
    return true;
}

bool ZipCentralDirectory::fail(const QString &message)
{
    m_error = message;
    return false;
}

} // namespace fourclip::plugin::packages
