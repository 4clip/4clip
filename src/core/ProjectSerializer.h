#pragma once

#include "Project.h"

#include <QByteArray>
#include <QString>
#include <QStringList>

namespace take {

// Preset do Take (.take): o Project inteiro em JSON, legível e estável entre versões.
//   - "take": versão do formato (CurrentVersion). Arquivo de versão mais nova é recusado.
//   - tipos de input gravados pelo nome do enum ("Camera", "Video"...), não pelo número,
//     para que reordenar InputKind não estrague presets antigos.
//   - campos ausentes ficam com o padrão; tipos de input desconhecidos são pulados e
//     avisados em `warnings` (ex.: preset de um plugin que não está instalado).
namespace ProjectSerializer {

inline constexpr int CurrentVersion = 1;

QByteArray toJson(const Project &project);

// false se o arquivo não é um preset que esta versão lê; o motivo vai em `error`.
bool fromJson(const QByteArray &json, Project *project, QString *error, QStringList *warnings = nullptr);

} // namespace ProjectSerializer
} // namespace take
