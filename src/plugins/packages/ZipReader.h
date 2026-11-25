#pragma once

#include "ZipEntry.h"

#include <QFile>
#include <QList>

#include <optional>

namespace fourclip::plugin::packages {

// Lê um zip de um arquivo, uma entrada por vez (o arquivo não é carregado inteiro). Tudo o que
// vem do zip é tratado como hostil: o diretório central é validado ao abrir
// (ZipCentralDirectory) e cada leitura confere cabeçalho local, tamanho real e CRC.
class ZipReader
{
public:
    explicit ZipReader(const ZipLimits &limits = {});

    bool open(const QString &path);
    QList<ZipEntry> entries() const { return m_entries; }
    std::optional<ZipEntry> find(const QString &name) const;
    // Conteúdo descompactado e conferido; nullopt (com errorString) se algo não bater.
    std::optional<QByteArray> read(const ZipEntry &entry);
    QString errorString() const { return m_error; }

private:
    std::optional<qint64> dataOffset(const ZipEntry &entry);
    std::optional<QByteArray> decode(const ZipEntry &entry, const QByteArray &raw);
    std::nullopt_t fail(const QString &message);

    ZipLimits m_limits;
    QFile m_file;
    QList<ZipEntry> m_entries;
    qint64 m_directoryOffset = 0;
    QString m_error;
};

} // namespace fourclip::plugin::packages
