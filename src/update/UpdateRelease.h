#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QString>
#include <QUrl>
#include <QVersionNumber>

namespace airo {

// O pacote de um sistema numa versão publicada (Airo-macOS-arm64.dmg, Airo-Windows-x64.zip,
// Airo-Linux-x86_64.AppImage), como o feed assinado descreve.
struct UpdatePackage
{
    QString name;      // nome do arquivo, sem pasta
    QUrl url;          // https (http só em 127.0.0.1, nos testes)
    qint64 size = 0;   // bytes; o download não aceita nada além disso
    QByteArray sha256; // 32 bytes crus
};

// Uma versão do Airo que o feed anuncia, já com o pacote deste sistema.
struct UpdateRelease
{
    QVersionNumber version;
    QString notes; // texto simples, uma novidade por linha
    QDateTime publishedAt;
    UpdatePackage package;
};

} // namespace airo
