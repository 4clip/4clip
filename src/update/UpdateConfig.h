#pragma once

#include "TrustedKeys.h"

#include <QString>
#include <QUrl>
#include <QVersionNumber>

namespace fourclip {

// De onde e com que chaves este 4clip procura atualizações. O app usa forThisBuild(); os testes
// montam a sua (feed em 127.0.0.1 e uma chave de teste).
struct UpdateConfig
{
    // Link fixo da última release do repositório público, que o site também usa.
    static constexpr QLatin1StringView StableFeedUrl {
        "https://github.com/4clip/downloads/releases/latest/download/4clip-update.json"};
    static constexpr QLatin1StringView SignatureSuffix {".sig"};

    QUrl feedUrl;
    plugin::packages::TrustedKeys keys;
    QString platform; // chave do pacote no feed; vazio: sistema sem pacote publicado
    QVersionNumber currentVersion;

    QUrl signatureUrl() const;
    // Sem chave embutida ou sem pacote para este sistema, o 4clip não procura atualizações.
    bool isUsable() const { return !keys.isEmpty() && !platform.isEmpty() && !currentVersion.isNull(); }

    static UpdateConfig forThisBuild();
    // "macos-arm64", "windows-x64", "linux-x86_64" ou vazio (os três pacotes da release).
    static QString thisPlatform();
};

// Chaves públicas Ed25519 de atualização embutidas no 4clip (base64 dos 32 bytes crus). Ficam em
// UpdateKeys.cpp, um arquivo só para elas: a pipeline confere ali que a chave que assina a
// release é uma destas (docs/ATUALIZACOES.md).
QList<QByteArray> embeddedUpdateKeys();

} // namespace fourclip
