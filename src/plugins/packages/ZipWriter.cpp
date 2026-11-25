#include "ZipWriter.h"

#include "ZipCodec.h"
#include "ZipFormat.h"

#include <QSaveFile>
#include <QtEndian>

namespace fourclip::plugin::packages {

using namespace ZipFormat;

namespace {

constexpr quint32 DirectoryMode = UnixDirectory | 0755;

void put16(QByteArray &out, quint16 value)
{
    char bytes[2];
    qToLittleEndian(value, bytes);
    out.append(bytes, 2);
}

void put32(QByteArray &out, quint32 value)
{
    char bytes[4];
    qToLittleEndian(value, bytes);
    out.append(bytes, 4);
}

// Campos comuns aos cabeçalhos local e central, a partir de "version needed".
void putCommon(QByteArray &out, quint16 method, quint32 crc, quint32 compressed, quint32 size)
{
    put16(out, VersionNeeded);
    put16(out, FlagUtf8Names);
    put16(out, method);
    put32(out, 0); // hora e data: zero deixa o pacote reproduzível
    put32(out, crc);
    put32(out, compressed);
    put32(out, size);
}

} // namespace

void ZipWriter::addFile(const QString &name, const QByteArray &data, const FileOptions &options)
{
    Item item;
    item.name = name.toUtf8();
    item.method = options.method == ZipEntry::Method::Deflated ? MethodDeflated : MethodStored;
    item.stored = item.method == MethodDeflated ? ZipCodec::deflateRaw(data) : data;
    item.crc32 = ZipCodec::crc32(data);
    item.size = static_cast<quint32>(data.size());
    item.unixMode = options.unixMode;
    m_items.append(item);
}

void ZipWriter::addDirectory(const QString &name)
{
    const QString directory = name.endsWith(QLatin1Char('/')) ? name : name + QLatin1Char('/');
    addFile(directory, {}, FileOptions {ZipEntry::Method::Stored, DirectoryMode});
}

QByteArray ZipWriter::toByteArray() const
{
    QByteArray out;
    QList<Item> items = m_items;
    for (Item &item : items) {
        item.offset = static_cast<quint32>(out.size());
        out += localHeader(item);
        out += item.stored;
    }
    const auto directoryOffset = static_cast<quint32>(out.size());
    for (const Item &item : std::as_const(items))
        out += centralHeader(item);
    out += endOfCentral(static_cast<quint32>(out.size()) - directoryOffset, directoryOffset);
    return out;
}

bool ZipWriter::writeTo(const QString &path) const
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.write(toByteArray());
    return file.commit();
}

QByteArray ZipWriter::localHeader(const Item &item)
{
    QByteArray out;
    put32(out, LocalHeaderSignature);
    putCommon(out, item.method, item.crc32, static_cast<quint32>(item.stored.size()), item.size);
    put16(out, static_cast<quint16>(item.name.size()));
    put16(out, 0); // sem campo extra
    return out + item.name;
}

QByteArray ZipWriter::centralHeader(const Item &item)
{
    QByteArray out;
    put32(out, CentralHeaderSignature);
    put16(out, MadeByUnix | VersionNeeded);
    putCommon(out, item.method, item.crc32, static_cast<quint32>(item.stored.size()), item.size);
    put16(out, static_cast<quint16>(item.name.size()));
    put16(out, 0); // campo extra
    put16(out, 0); // comentário
    put16(out, 0); // disco inicial
    put16(out, 0); // atributos internos
    put32(out, item.unixMode << UnixModeShift);
    put32(out, item.offset);
    return out + item.name;
}

QByteArray ZipWriter::endOfCentral(quint32 directorySize, quint32 directoryOffset) const
{
    QByteArray out;
    put32(out, EndOfCentralSignature);
    put16(out, 0); // este disco
    put16(out, 0); // disco do diretório central
    put16(out, static_cast<quint16>(m_items.size()));
    put16(out, static_cast<quint16>(m_items.size()));
    put32(out, directorySize);
    put32(out, directoryOffset);
    put16(out, 0); // comentário
    return out;
}

} // namespace fourclip::plugin::packages
