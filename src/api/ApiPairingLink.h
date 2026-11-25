#pragma once

#include "ApiEndpoint.h"

#include <QString>

namespace fourclip {

// O link do QR do pareamento, no formato combinado com o app (docs/API.md):
//   fourclip://pair?host=192.168.0.10&port=4600&code=482913&name=MacBook%20da%20m%C3%ADdia&http=4601
// `name` em UTF-8 com codificação de URL; `http` só com a API HTTP ligada. Se o link não cabe
// num QR (nome muito longo), sai sem o `name`, que é opcional. Domínio puro.
namespace ApiPairingLink {

// Vazio sem host (ou com o de loopback: computador sem rede), sem WebSocket ligado ou sem
// código (só dígitos).
QString build(const ApiEndpoint &endpoint, const QString &code);

} // namespace ApiPairingLink
} // namespace fourclip
