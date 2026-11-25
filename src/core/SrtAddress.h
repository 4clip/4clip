#pragma once

#include "StreamSource.h"

#include <QString>

namespace fourclip {

// Edição do endereço SRT pelo formulário (servidor, porta, modo, Stream ID), sempre mantendo os
// outros parâmetros que o operador pôs no endereço. Domínio puro: só texto.
namespace SrtAddress {

// Troca só a porta (servidor e parâmetros continuam).
QString withPort(const QString &url, int port);
// Troca o servidor. `hostText` pode vir como "192.168.0.20:9000" (o formato que o próprio 4clip
// mostra a quem envia): aí a porta também muda.
QString withHost(const QString &url, const QString &hostText);
// Listener escuta em todas as interfaces (0.0.0.0); caller começa sem servidor, para o operador
// digitar. A porta e os parâmetros ficam.
QString forMode(const QString &url, StreamSource::SrtMode mode);
// Modo de um endereço colado inteiro: o parâmetro "mode=listener|caller" decide quando existe;
// senão, com servidor o 4clip chama (caller) e sem servidor ou com 0.0.0.0 o 4clip espera (listener).
StreamSource::SrtMode modeOf(const QString &url);

// Servidor que quer dizer "todas as interfaces" (vazio, 0.0.0.0 ou ::). A única regra do curinga:
// StreamUrl e o formulário usam esta.
bool isAnyInterface(const QString &host);

// "Escutar em" do listener: o endereço local em que ele escuta, vazio para todas as interfaces
// (sem servidor, 0.0.0.0 ou ::).
QString listenHostOf(const QString &url);
// Troca o endereço local do listener (vazio = todas as interfaces). Porta e parâmetros ficam.
QString withListenHost(const QString &url, const QString &host);

QString streamIdOf(const QString &url);
// Vazio tira o parâmetro.
QString withStreamId(const QString &url, const QString &streamId);

} // namespace SrtAddress
} // namespace fourclip
