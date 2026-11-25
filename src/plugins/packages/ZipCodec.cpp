#include "ZipCodec.h"

#include <zlib.h>

#include <limits>

namespace fourclip::plugin::packages::ZipCodec {

namespace {

// zlib trabalha com uInt; blocos menores que isso cobrem entradas de qualquer tamanho.
constexpr qint64 ChunkSize = 1 << 20;
// Janela do deflate cru: bits negativos dizem à zlib que não há cabeçalho nem trailer.
constexpr int RawWindowBits = -MAX_WBITS;
constexpr int DefaultMemLevel = 8;

uInt chunkOf(qint64 remaining)
{
    return static_cast<uInt>(std::min(remaining, ChunkSize));
}

// Alimenta o inflate em blocos e para assim que a saída passaria do esperado.
bool inflateInto(z_stream &stream, const QByteArray &compressed, QByteArray &out, qint64 expectedSize)
{
    qint64 consumed = 0;
    int status = Z_OK;
    while (status != Z_STREAM_END) {
        if (stream.avail_in == 0 && consumed < compressed.size()) {
            stream.next_in = reinterpret_cast<Bytef *>(const_cast<char *>(compressed.constData() + consumed));
            stream.avail_in = chunkOf(compressed.size() - consumed);
            consumed += stream.avail_in;
        }
        // Um byte a mais que o esperado: se a zlib o preencher, o tamanho declarado mentiu.
        const qint64 room = expectedSize + 1 - static_cast<qint64>(stream.total_out);
        stream.next_out = reinterpret_cast<Bytef *>(out.data() + stream.total_out);
        stream.avail_out = chunkOf(room);
        status = inflate(&stream, Z_NO_FLUSH);
        if (status != Z_OK && status != Z_STREAM_END)
            return false;
        if (static_cast<qint64>(stream.total_out) > expectedSize)
            return false;
    }
    return static_cast<qint64>(stream.total_out) == expectedSize;
}

} // namespace

std::optional<QByteArray> inflateRaw(const QByteArray &compressed, qint64 expectedSize)
{
    if (expectedSize < 0 || expectedSize >= std::numeric_limits<qsizetype>::max())
        return std::nullopt;
    z_stream stream {};
    if (inflateInit2(&stream, RawWindowBits) != Z_OK)
        return std::nullopt;
    QByteArray out(static_cast<qsizetype>(expectedSize + 1), Qt::Uninitialized);
    const bool ok = inflateInto(stream, compressed, out, expectedSize);
    inflateEnd(&stream);
    if (!ok)
        return std::nullopt;
    out.truncate(static_cast<qsizetype>(expectedSize));
    return out;
}

QByteArray deflateRaw(const QByteArray &data)
{
    z_stream stream {};
    if (deflateInit2(&stream, Z_DEFAULT_COMPRESSION, Z_DEFLATED, RawWindowBits, DefaultMemLevel,
                     Z_DEFAULT_STRATEGY)
        != Z_OK)
        return {};
    QByteArray out(static_cast<qsizetype>(deflateBound(&stream, static_cast<uLong>(data.size()))),
                   Qt::Uninitialized);
    stream.next_in = reinterpret_cast<Bytef *>(const_cast<char *>(data.constData()));
    stream.avail_in = static_cast<uInt>(data.size());
    stream.next_out = reinterpret_cast<Bytef *>(out.data());
    stream.avail_out = static_cast<uInt>(out.size());
    const int status = deflate(&stream, Z_FINISH);
    out.truncate(static_cast<qsizetype>(stream.total_out));
    deflateEnd(&stream);
    return status == Z_STREAM_END ? out : QByteArray();
}

quint32 crc32(const QByteArray &data)
{
    uLong crc = ::crc32(0L, Z_NULL, 0);
    qint64 offset = 0;
    while (offset < data.size()) {
        const uInt length = chunkOf(data.size() - offset);
        crc = ::crc32(crc, reinterpret_cast<const Bytef *>(data.constData() + offset), length);
        offset += length;
    }
    return static_cast<quint32>(crc);
}

} // namespace fourclip::plugin::packages::ZipCodec
