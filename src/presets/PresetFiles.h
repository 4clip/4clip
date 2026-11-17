#pragma once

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
// anterior continua inteiro. false com o motivo em `error`.
bool save(const QString &path, const Project &project, QString *error);
bool load(const QString &path, Project *project, QString *error, QStringList *warnings = nullptr);
std::optional<PresetSummary> summarize(const QString &path);

// Pasta padrão dos presets (Documentos/Take) e um caminho livre para um nome.
QString defaultFolder();
QString suggestedPath(const QString &folder, const QString &name);

} // namespace PresetFiles
} // namespace take
