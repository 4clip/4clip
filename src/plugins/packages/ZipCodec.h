#pragma once

#include <QByteArray>

#include <optional>

namespace fourclip::plugin::packages {

// Compressão "deflate" crua (sem cabeçalho zlib), como dentro de um zip, e o CRC-32 do zip.
// Funções livres sobre a zlib: não guardam estado.
namespace ZipCodec {

// Descompacta `compressed` esperando exatamente `expectedSize` bytes. Devolve nullopt se o
// fluxo estiver corrompido, terminar antes ou produzir mais do que o esperado (bomba de zip).
std::optional<QByteArray> inflateRaw(const QByteArray &compressed, qint64 expectedSize);
QByteArray deflateRaw(const QByteArray &data);
quint32 crc32(const QByteArray &data);

} // namespace ZipCodec

} // namespace fourclip::plugin::packages
