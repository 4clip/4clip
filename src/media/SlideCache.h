#pragma once

#include <QString>

namespace fourclip {

// Onde fica a conversão de uma apresentação (SlideFiles::isPresentation) para o input de
// Slides. O preset guarda o arquivo original; a conversão mora no cache do app (sobrevive a
// fechar o preset e o 4clip), com o nome tirado do caminho, do tamanho e da data de
// modificação do original. Se o original muda, o nome muda e a conversão é refeita (a velha
// fica esquecida no cache).
//
// A conversão é um PDF (Keynote, LibreOffice, PowerPoint do Mac) ou uma pasta de imagens dos
// slides já prontas (PowerPoint do Windows; SlidePageFolder).
namespace SlideCache {

// Caminho do PDF convertido de `original` (existindo ou não).
QString pdfFor(const QString &original);
// Pasta das imagens dos slides de `original` (existindo ou não).
QString pagesFolderFor(const QString &original);
// true se a conversão do original como ele está agora já existe (PDF ou imagens completas).
bool isReady(const QString &original);

} // namespace SlideCache
} // namespace fourclip
