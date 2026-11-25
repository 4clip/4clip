#pragma once

#include <QSize>
#include <QString>
#include <QStringList>

namespace fourclip {

// Páginas de um PDF como imagens, para os inputs de Slides.
// A renderização é feita uma vez por arquivo (e de novo se ele mudar) e fica em cache
// na pasta de cache do app, então abrir o mesmo evento de novo é instantâneo.
namespace SlideDeck {

// Total de páginas; 0 se o arquivo não abre.
int pageCount(const QString &pdfFile);

// Caminhos PNG de cada página, cabendo em `size` sem distorcer (fundo branco).
// Em caso de falha devolve vazio e explica em `error`. Sem arquivo (caminho vazio), devolve
// vazio sem erro.
QStringList renderPages(const QString &pdfFile, QSize size, QString *error);

} // namespace SlideDeck
} // namespace fourclip
