#pragma once

#include "Project.h"

#include <QByteArray>
#include <QString>
#include <QStringList>

namespace airo {

// Preset do Airo (.airo): o Project inteiro em JSON, legível e estável entre versões.
//   - "airo": versão do formato (CurrentVersion). Arquivo de versão mais nova é recusado.
//   - tipos de input gravados pelo nome do enum ("Camera", "Video"...), não pelo número,
//     para que reordenar InputKind não estrague presets antigos.
//   - "parts": as partes opcionais que o arquivo guarda (PresetParts). As de fora não são
//     gravadas e abrem com o padrão; preset sem "parts" (gravado antes dele) guarda todas. É um
//     campo a mais, não uma versão nova: um Airo anterior ignora "parts" e abre a parte que falta
//     com o padrão, que é o mesmo resultado.
//     A transmissão nunca leva as chaves (ficam no cofre do sistema, pelo id do destino).
//   - "transitions": os 4 botões do painel (TransitionButtonList); a transição própria de um
//     input vai em "transition" dentro dele, só quando existe.
//   - campos ausentes ficam com o padrão; tipos de input desconhecidos são pulados e
//     avisados em `warnings` (ex.: preset de um plugin que não está instalado).
//   - campos de arquivo de mídia (ver MediaPaths): caminho absoluto ou relativo à pasta do
//     .airo ("Culto - mídias/abertura.mp4", com "/" em qualquer sistema). Relativo é só o que
//     está numa pasta "… - mídias" ao lado do .airo (mídias empacotadas): o preset funciona
//     num pendrive ou em outro computador; o resto fica absoluto. O serializer guarda o texto como vem; quem resolve contra a pasta
//     é PresetFiles (ao ler) e quem decide gravar relativo também (ao salvar).
namespace ProjectSerializer {

// Só muda quando um Airo anterior leria o arquivo errado; campos novos com padrão não contam.
inline constexpr int CurrentVersion = 1;

QByteArray toJson(const Project &project);

// false se o arquivo não é um preset que esta versão lê; o motivo vai em `error`.
bool fromJson(const QByteArray &json, Project *project, QString *error, QStringList *warnings = nullptr);

} // namespace ProjectSerializer
} // namespace airo
