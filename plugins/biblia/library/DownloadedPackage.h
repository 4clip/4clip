#pragma once

#include "BiblePackage.h"

#include <QByteArray>
#include <QString>

namespace fourclip::biblia {

// Pacote de uma versão recebido do servidor e já conferido (sha256 do corpo igual ao
// X-Content-SHA256, formato válido, id certo). `bytes` são exatamente os recebidos: é o que se
// grava em disco, para a conferência valer de novo ao ler.
struct DownloadedPackage
{
    QByteArray bytes;
    BiblePackage package;
    QString sha256; // hex minúsculo do corpo
    QString etag;   // valor do ETag sem aspas (vazio se o servidor não mandou)
};

} // namespace fourclip::biblia
