#pragma once

#include <QString>
#include <QStringList>

namespace fourclip {

// Arquivos que o input de Slides abre: PDF direto, ou uma apresentação do PowerPoint, Keynote
// ou Impress, que vira PDF antes (SlideConversionController).
namespace SlideFiles {

// Extensões de apresentação que viram PDF ("pptx", "ppt", "key", "odp").
const QStringList &presentationSuffixes();
// Todas as aceitas, como filtro de seletor de arquivo: "*.pdf *.pptx …".
QString filePatterns();

bool isPdf(const QString &file);
bool isPresentation(const QString &file);
bool accepts(const QString &file);

} // namespace SlideFiles
} // namespace fourclip
