#pragma once

#include "Input.h"
#include "Project.h"

#include <QList>
#include <QString>
#include <QStringList>
#include <QVariantMap>

#include <functional>

namespace fourclip {

// Os campos de arquivo de um input, num lugar só. Hoje: "file" (Imagem, Vídeo, Slides), o
// "file" de cada item de "items" (Lista) e o vídeo e a trilha do stinger da transição própria
// do input. Um tipo novo que guarde arquivo entra aqui, e arquivos faltando, Localizar,
// caminhos relativos e empacotar passam a valer para ele. As funções de Project somam os
// arquivos dos botões de transição (stinger) aos dos inputs.
namespace MediaPaths {

// Recebe um caminho e devolve o novo (ou o mesmo, para não mudar).
using PathMap = std::function<QString(const QString &)>;

QStringList filesOf(const QVariantMap &settings);
QStringList filesOf(const Input &input);
QStringList filesOf(const QList<Input> &inputs); // sem repetidos, na ordem da grade
QStringList filesOf(const TransitionSpec &spec);
QStringList filesOf(const TransitionButtons &buttons); // sem repetidos, na ordem dos botões
QStringList filesOf(const Project &project);           // inputs e depois botões, sem repetidos

// Troca cada caminho de arquivo pelo que `map` devolver. true se algum mudou.
bool mapFiles(QVariantMap &settings, const PathMap &map);
bool mapFiles(Input &input, const PathMap &map);
void mapFiles(QList<Input> &inputs, const PathMap &map);
bool mapFiles(TransitionSpec &spec, const PathMap &map);
void mapFiles(Project &project, const PathMap &map);

// Caminho relativo à pasta quando o arquivo está dentro dela (ou de uma subpasta); senão,
// o caminho como veio. O .4clip usa só para as mídias empacotadas (ver PresetFiles::save).
QString relativeTo(const QString &file, const QString &folder);
// Caminho relativo resolvido contra a pasta; absoluto e vazio ficam como estão.
QString resolve(const QString &file, const QString &folder);

} // namespace MediaPaths
} // namespace fourclip
