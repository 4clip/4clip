#pragma once

#include <QString>
#include <QStringList>

namespace fourclip {

// Pasta com as imagens das páginas de um arquivo de Slides: page-001.png, page-002.png… (a
// primeira página tem índice 0). Quem grava as imagens de uma vez (o PowerPoint do Windows, ao
// converter) termina gravando um marcador com o total; sem ele, a pasta está pela metade
// (conversão em curso, cancelada ou morta) e não vale.
namespace SlidePageFolder {

QString pagePath(const QString &folder, int index);
// As páginas da pasta marcada como completa, em ordem; vazio se ela não está completa ou se
// falta alguma imagem.
QStringList pages(const QString &folder);
// Quantas páginas seguidas, a partir da primeira, já existem (com ou sem marcador).
int writtenCount(const QString &folder);
// Grava o marcador com `count` (> 0). false se não conseguiu.
bool markComplete(const QString &folder, int count);
// Apaga a pasta, se existe, e a cria vazia.
void reset(const QString &folder);

} // namespace SlidePageFolder
} // namespace fourclip
