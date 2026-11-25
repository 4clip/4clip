#pragma once

#include "ZipEntry.h"

#include <QByteArray>
#include <QList>
#include <QString>

namespace fourclip::plugin::packages {

// Monta um zip na memória (pacotes de plugin são pequenos). Usado pela ferramenta
// fourclip-plugin-pack e pelos testes. Não valida nomes: quem chama decide o que entra; o
// ZipReader é que recusa o que for perigoso.
class ZipWriter
{
public:
    struct FileOptions
    {
        ZipEntry::Method method = ZipEntry::Method::Deflated;
        quint32 unixMode = 0100644; // tipo + permissões, como em st_mode
    };

    void addFile(const QString &name, const QByteArray &data, const FileOptions &options);
    void addFile(const QString &name, const QByteArray &data) { addFile(name, data, FileOptions {}); }
    void addDirectory(const QString &name);

    QByteArray toByteArray() const;
    bool writeTo(const QString &path) const;

private:
    struct Item
    {
        QByteArray name;
        QByteArray stored; // já comprimido, se for o caso
        quint16 method = 0;
        quint32 crc32 = 0;
        quint32 size = 0;
        quint32 unixMode = 0;
        quint32 offset = 0;
    };

    static QByteArray localHeader(const Item &item);
    static QByteArray centralHeader(const Item &item);
    QByteArray endOfCentral(quint32 directorySize, quint32 directoryOffset) const;

    QList<Item> m_items;
};

} // namespace fourclip::plugin::packages
