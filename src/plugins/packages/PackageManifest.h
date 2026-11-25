#pragma once

#include "PluginTypes.h"

#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>

namespace fourclip::plugin::packages {

// plugin.json de um pacote .4clipplugin, já validado (PackageManifestParser). Os textos (nome
// das ações, dos eventos...) vêm como o autor escreveu: o processo do plugin os registra de
// novo, traduzidos, quando é ativado.
struct PackageManifest
{
    QString id;
    QString name;
    QString version;
    QString vendor;
    QString description;
    int apiMin = ApiVersion;
    int apiMax = ApiVersion;
    QStringList permissions;
    QList<Event> events;
    QList<Action> actions;
    QList<InputType> inputTypes; // só typeId, name, category e hint
    QMap<QString, QString> platforms; // "macos-arm64" → "bin/macos-arm64/<exe>"

    // Caminho do executável dentro do pacote para a plataforma; vazio se não houver.
    QString executableFor(const QString &platform) const { return platforms.value(platform); }
    bool supportsApi(int api) const { return apiMin <= api && api <= apiMax; }
    // apiVersion = ApiVersion se a faixa a aceita, senão apiMax (o registro recusa).
    Manifest toPluginManifest() const;
};

} // namespace fourclip::plugin::packages
