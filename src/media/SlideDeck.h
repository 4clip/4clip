#pragma once

#include <QSize>
#include <QString>
#include <QStringList>

namespace fourclip {

// Páginas de um PDF como imagens, para os inputs de Slides.
// Aceita também a apresentação original (.pptx, .key…): abre o PDF convertido dela no cache
// (SlidePdfCache). Enquanto a conversão não existe, é como um arquivo vazio, sem erro: o
// SlideConversionController converte e recria a fonte quando termina.
// A renderização é feita uma vez por arquivo (e de novo se ele mudar) e fica em cache
// na pasta de cache do app, então abrir o mesmo evento de novo é instantâneo.
namespace SlideDeck {

// Total de páginas; 0 se o arquivo não abre (ou ainda não foi convertido).
int pageCount(const QString &file);

// Caminhos PNG de cada página, cabendo em `size` sem distorcer (fundo branco).
// Em caso de falha devolve vazio e explica em `error`. Sem arquivo (caminho vazio), devolve
// vazio sem erro.
QStringList renderPages(const QString &file, QSize size, QString *error);

} // namespace SlideDeck
} // namespace fourclip
