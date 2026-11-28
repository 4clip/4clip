#pragma once

#include <QString>

namespace fourclip {

// Onde fica o PDF de uma apresentação (SlideFiles::isPresentation) convertida para o input de
// Slides. O preset guarda o arquivo original; o PDF mora no cache do app, com o nome tirado do
// caminho, do tamanho e da data de modificação do original. Se o original muda, o nome muda e
// a conversão é refeita (o PDF velho fica esquecido no cache).
namespace SlidePdfCache {

// Caminho do PDF convertido de `original` (existindo ou não).
QString pdfFor(const QString &original);
// true se o PDF convertido do original como ele está agora já existe.
bool isReady(const QString &original);
// O PDF que se abre para `file`: ele mesmo se já é PDF; o convertido se é apresentação; vazio
// se a conversão ainda não existe ou o tipo não é aceito.
QString resolve(const QString &file);

} // namespace SlidePdfCache
} // namespace fourclip
