#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QMap>
#include <QString>

#include <optional>

namespace fourclip::plugin::packages {

// <raiz>/<id>/install.json: as versões instaladas lado a lado e qual está ativa.
//     { "active": "1.2.0",
//       "versions": { "1.2.0": { "signed": true, "keyId": "loja-2026",
//                                "digest": "<sha256 hex>", "installedAt": "2026-11-18T12:00:00Z" } } }
// O digest é o hash do conteúdo na instalação: ao carregar, o 4clip recalcula e compara.
struct InstallRecord
{
    struct Version
    {
        bool isSigned = false;
        QString keyId;
        QByteArray digest; // 32 bytes crus
        QDateTime installedAt;
    };

    static inline const QString FileName = QStringLiteral("install.json");

    QString active;
    QMap<QString, Version> versions;

    // nullopt se o arquivo não existe ou não é um registro válido.
    static std::optional<InstallRecord> load(const QString &pluginDirectory);
    bool save(const QString &pluginDirectory) const;
};

} // namespace fourclip::plugin::packages
