#pragma once

#include "MediaRelocation.h"
#include "Project.h"

#include <QDateTime>
#include <QString>
#include <QStringList>

#include <optional>

namespace airo {

// Resumo de um preset para listas (tela de presets): lido do arquivo, sem abrir no motor.
struct PresetSummary
{
    QString path;
    QString name;
    QString description;
    int inputCount = 0;
    QString formatLabel;
    QDateTime modified;
    int missingFiles = 0;
};

// Leitura e gravação de arquivos .airo (o formato está em ProjectSerializer).
namespace PresetFiles {

inline constexpr auto Extension = "airo";

// Grava de forma segura (arquivo temporário + troca): se faltar luz no meio, o preset
// anterior continua inteiro. false com o motivo em `error`. Mídias empacotadas (numa pasta
// "… - mídias" logo dentro da pasta do .airo) são gravadas com caminho relativo a ela; todas
// as outras, com o caminho absoluto, mesmo numa subpasta comum da pasta do .airo.
bool save(const QString &path, const Project &project, QString *error);
// Lê o preset com os caminhos de mídia relativos já resolvidos contra a pasta do .airo.
bool load(const QString &path, Project *project, QString *error, QStringList *warnings = nullptr);
// Troca caminhos de mídia direto no JSON do .airo, sem passar pelo Project: inputs de plugin
// que não está instalado e campos de versões mais novas continuam intactos. Gravação segura.
bool relocate(const QString &path, const QList<Relocation> &relocations, QString *error);
std::optional<PresetSummary> summarize(const QString &path);

// Pasta padrão dos presets (Documentos/Airo) e um caminho livre para um nome.
QString defaultFolder();
QString suggestedPath(const QString &folder, const QString &name);

} // namespace PresetFiles
} // namespace airo
