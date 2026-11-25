#pragma once

#include "UpdateRelease.h"

#include <QByteArray>
#include <QString>

namespace fourclip {

// Lê o 4clip-update.json que a release publica (docs/ATUALIZACOES.md):
//     { "format": 1, "channel": "stable", "version": "0.1.3", "publishedAt": "2026-12-02T12:00:00Z",
//       "notes": "…", "packages": { "macos-arm64": { "name": "4clip-macOS-arm64.dmg",
//       "url": "https://…", "size": 212000000, "sha256": "<hex>" }, … } }
// Só depois de conferir a assinatura (UpdateFeedSignature): aqui só a forma e os limites.
class UpdateFeed
{
public:
    static constexpr int Format = 1;
    static constexpr qint64 MaxSize = 64 * 1024; // o feed inteiro
    static constexpr qsizetype MaxNotesLength = 8000;
    static constexpr qint64 MaxPackageSize = qint64(2) * 1024 * 1024 * 1024;

    enum class Status {
        Ok,
        Invalid,  // não é JSON, formato ou canal diferente, campo faltando ou fora do limite
        NoPackage // a versão existe, mas sem pacote para este sistema
    };

    struct Result
    {
        Status status = Status::Invalid;
        UpdateRelease release;
    };

    // `platform`: a chave em "packages" ("macos-arm64", "windows-x64", "linux-x86_64").
    static Result parse(const QByteArray &json, const QString &platform);
    // https, ou http só em 127.0.0.1/localhost (o feed de teste). Vale para o feed e os pacotes.
    static bool isAllowedUrl(const QUrl &url);
};

} // namespace fourclip
