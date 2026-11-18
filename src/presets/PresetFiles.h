#pragma once

#include "MediaRelocation.h"
#include "Project.h"

#include <QDateTime>
#include <QString>
#include <QStringList>

#include <optional>

namespace take {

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

// Leitura e gravação de arquivos .take (o formato está em ProjectSerializer).
namespace PresetFiles {

inline constexpr auto Extension = "take";

// Grava de forma segura (arquivo temporário + troca): se faltar luz no meio, o preset
// anterior continua inteiro. false com o motivo em `error`. Mídias empacotadas (numa pasta
// "… - mídias" logo dentro da pasta do .take) são gravadas com caminho relativo a ela; todas
// as outras, com o caminho absoluto, mesmo numa subpasta comum da pasta do .take.
bool save(const QString &path, const Project &project, QString *error);
// Lê o preset com os caminhos de mídia relativos já resolvidos contra a pasta do .take.
bool load(const QString &path, Project *project, QString *error, QStringList *warnings = nullptr);
// Troca caminhos de mídia direto no JSON do .take, sem passar pelo Project: inputs de plugin
// que não está instalado e campos de versões mais novas continuam intactos. Gravação segura.
bool relocate(const QString &path, const QList<Relocation> &relocations, QString *error);
std::optional<PresetSummary> summarize(const QString &path);

// Pasta padrão dos presets (Documentos/Take) e um caminho livre para um nome.
QString defaultFolder();
QString suggestedPath(const QString &folder, const QString &name);

} // namespace PresetFiles
} // namespace take
