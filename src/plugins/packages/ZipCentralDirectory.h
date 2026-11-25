#pragma once

#include "ZipEntry.h"

#include <QByteArray>
#include <QList>
#include <QSet>
#include <QString>

class QIODevice;

namespace fourclip::plugin::packages {

// Lê e valida o diretório central de um zip: acha o fim do diretório, confere cada cabeçalho
// e recusa nomes perigosos, duplicados, symlinks, criptografia, zip64 e entradas acima dos
// limites. Não descompacta nada (isso é do ZipReader).
class ZipCentralDirectory
{
public:
    explicit ZipCentralDirectory(const ZipLimits &limits);

    bool read(QIODevice &device);
    QList<ZipEntry> entries() const { return m_entries; }
    // Onde começa o diretório central: os dados das entradas precisam terminar antes dele.
    qint64 offset() const { return m_offset; }
    QString errorString() const { return m_error; }

private:
    struct Header;

    bool locateEnd(QIODevice &device, QByteArray &end);
    bool readEnd(const QByteArray &end, qint64 endOffset);
    bool parseEntries(const QByteArray &directory, int count);
    bool parseHeader(const QByteArray &directory, qsizetype &at, ZipEntry &entry);
    bool acceptHeader(const Header &header, ZipEntry &entry);
    bool acceptName(const QByteArray &rawName, ZipEntry &entry);
    bool acceptSizes(const ZipEntry &entry);
    bool fail(const QString &message);

    ZipLimits m_limits;
    QList<ZipEntry> m_entries;
    QSet<QString> m_seenNames;
    qint64 m_offset = 0;
    qint64 m_size = 0;
    qint64 m_totalSize = 0;
    QString m_error;
};

} // namespace fourclip::plugin::packages
