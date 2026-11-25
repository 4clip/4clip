#pragma once

#include <QString>
#include <QtGlobal>

namespace fourclip::plugin::packages {

// Limites de leitura de um zip. Os padrões valem para pacotes .4clipplugin; os testes passam
// limites menores para exercitar cada recusa sem criar arquivos enormes.
struct ZipLimits
{
    static constexpr qint64 MiB = 1024 * 1024;

    int maxEntries = 2000;
    qint64 maxEntrySize = 128 * MiB; // descompactado
    qint64 maxTotalSize = 512 * MiB; // soma das entradas descompactadas
};

// Uma entrada do diretório central, já validada pelo ZipReader.
struct ZipEntry
{
    enum class Method { Stored, Deflated };

    QString name;         // caminho relativo com "/", sem "..", sem barra inicial
    Method method = Method::Stored;
    quint32 crc32 = 0;
    qint64 compressedSize = 0;
    qint64 size = 0;      // descompactado, como declarado
    qint64 localHeaderOffset = 0;
    quint32 unixMode = 0; // permissões Unix declaradas (0 quando o zip não traz)

    bool isDirectory() const { return name.endsWith(QLatin1Char('/')); }
};

} // namespace fourclip::plugin::packages
