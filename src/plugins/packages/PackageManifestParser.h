#pragma once

#include "PackageManifest.h"

#include <QByteArray>
#include <QJsonObject>
#include <QString>

#include <optional>

namespace fourclip::plugin::packages {

// Lê e valida o plugin.json. Confere só o próprio manifesto (formato, id, versão, faixa de
// API, caminhos dos executáveis); se os executáveis existem no pacote é o PluginPackage quem vê.
class PackageManifestParser
{
public:
    struct Result
    {
        std::optional<PackageManifest> manifest;
        QString error; // traduzido; vazio quando deu certo
    };

    static Result parse(const QByteArray &json);

private:
    explicit PackageManifestParser(const QJsonObject &root);

    Result run();
    bool readIdentity();
    bool readApiRange();
    bool readLists();
    bool readPlatforms();
    bool fail(const QString &message);

    QJsonObject m_root;
    PackageManifest m_manifest;
    QString m_error;
};

} // namespace fourclip::plugin::packages
