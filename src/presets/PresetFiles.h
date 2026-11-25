#pragma once

#include "MediaRelocation.h"
#include "Project.h"

#include <QDateTime>
#include <QString>
#include <QStringList>

#include <optional>

namespace fourclip {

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

// Leitura e gravação de arquivos .4clip (o formato está em ProjectSerializer).
namespace PresetFiles {

inline constexpr auto Extension = "4clip";

// Grava de forma segura (arquivo temporário + troca): se faltar luz no meio, o preset
// anterior continua inteiro. false com o motivo em `error`. Mídias empacotadas (numa pasta
// "… - mídias" logo dentro da pasta do .4clip) são gravadas com caminho relativo a ela; todas
// as outras, com o caminho absoluto, mesmo numa subpasta comum da pasta do .4clip.
bool save(const QString &path, const Project &project, QString *error);
// Lê o preset com os caminhos de mídia relativos já resolvidos contra a pasta do .4clip.
bool load(const QString &path, Project *project, QString *error, QStringList *warnings = nullptr);
// Troca caminhos de mídia direto no JSON do .4clip, sem passar pelo Project: inputs de plugin
// que não está instalado e campos de versões mais novas continuam intactos. Gravação segura.
bool relocate(const QString &path, const QList<Relocation> &relocations, QString *error);
std::optional<PresetSummary> summarize(const QString &path);

// Pasta padrão dos presets (Documentos/4clip) e um caminho livre para um nome.
QString defaultFolder();
QString suggestedPath(const QString &folder, const QString &name);

} // namespace PresetFiles
} // namespace fourclip
