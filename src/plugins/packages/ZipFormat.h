#pragma once

#include <QByteArray>
#include <QtEndian>

// Constantes do formato zip (APPNOTE.TXT da PKWARE) usadas pelo leitor e pelo gravador.
namespace fourclip::plugin::packages::ZipFormat {

inline constexpr quint32 LocalHeaderSignature = 0x04034b50;
inline constexpr quint32 CentralHeaderSignature = 0x02014b50;
inline constexpr quint32 EndOfCentralSignature = 0x06054b50;

inline constexpr int LocalHeaderSize = 30;
inline constexpr int CentralHeaderSize = 46;
inline constexpr int EndOfCentralSize = 22;
inline constexpr int MaxCommentSize = 0xFFFF;

inline constexpr quint16 MethodStored = 0;
inline constexpr quint16 MethodDeflated = 8;

inline constexpr quint16 FlagEncrypted = 0x0001;
inline constexpr quint16 FlagUtf8Names = 0x0800;

// Byte alto de "version made by": 3 = Unix (os atributos externos trazem o modo st_mode).
inline constexpr quint16 MadeByUnix = 3 << 8;
inline constexpr quint16 VersionNeeded = 20; // 2.0: deflate e pastas
inline constexpr int UnixModeShift = 16;

inline constexpr quint32 UnixTypeMask = 0170000;
inline constexpr quint32 UnixRegularFile = 0100000;
inline constexpr quint32 UnixDirectory = 0040000;
inline constexpr quint32 UnixSymlink = 0120000;

// Campos de 16/32 bits com este valor indicam zip64, que os pacotes não usam.
inline constexpr quint16 Zip64Marker16 = 0xFFFF;
inline constexpr quint32 Zip64Marker32 = 0xFFFFFFFF;

// Byte a byte, sem qFromLittleEndian sobre constData(): o GCC (-O3) não sabe que o QByteArray
// tem o tamanho conferido antes e acusa -Warray-bounds no dado vazio compartilhado.
inline quint16 u16(const QByteArray &bytes, qsizetype at)
{
    return quint16(quint8(bytes.at(at)) | quint16(quint8(bytes.at(at + 1))) << 8);
}

inline quint32 u32(const QByteArray &bytes, qsizetype at)
{
    return quint32(u16(bytes, at)) | quint32(u16(bytes, at + 2)) << 16;
}

} // namespace fourclip::plugin::packages::ZipFormat
