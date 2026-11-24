#pragma once

#include <QString>

class QNetworkReply;

// Motivos legíveis (traduzidos) para o operador quando a loja não responde como devia.
namespace airo::store::errors {

QString notConfigured();
QString unsafeAddress();
QString unsafePackageAddress();
QString notFound();
// Erro de rede ou HTTP da resposta; vazio se a resposta foi bem-sucedida.
QString fromReply(const QNetworkReply &reply);

} // namespace airo::store::errors
