#pragma once

#include "StreamSource.h"

#include <QString>

namespace take {

// Edição do endereço SRT pelo formulário (servidor, porta, modo, Stream ID), sempre mantendo os
// outros parâmetros que o operador pôs no endereço. Domínio puro: só texto.
namespace SrtAddress {

// Troca só a porta (servidor e parâmetros continuam).
QString withPort(const QString &url, int port);
// Troca o servidor. `hostText` pode vir como "192.168.0.20:9000" (o formato que o próprio Take
// mostra a quem envia): aí a porta também muda.
QString withHost(const QString &url, const QString &hostText);
// Listener escuta em todas as interfaces (0.0.0.0); caller começa sem servidor, para o operador
// digitar. A porta e os parâmetros ficam.
QString forMode(const QString &url, StreamSource::SrtMode mode);
// Modo de um endereço colado inteiro: com servidor, o Take chama (caller); sem servidor ou com
// 0.0.0.0, o Take espera (listener).
StreamSource::SrtMode modeOf(const QString &url);

QString streamIdOf(const QString &url);
// Vazio tira o parâmetro.
QString withStreamId(const QString &url, const QString &streamId);

} // namespace SrtAddress
} // namespace take
