#pragma once

#include "Input.h"
#include "StreamSource.h"

#include <QList>
#include <QString>

#include <functional>

namespace fourclip {

// Endereços de input Stream: que protocolo é, se dá para abrir e como aparece para o operador.
// Domínio puro (sem rede): a conexão de verdade é do motor.
namespace StreamUrl {

enum class Protocol { Unknown, Srt, Rtmp, Rtsp, Http, Rist, Udp };

Protocol protocolOf(const QString &url);
// "SRT", "RTMPS", "HLS" (http(s) terminando em .m3u8), "HTTP"... Vazio se desconhecido.
QString protocolName(const QString &url);

// Vazio quando dá para abrir; senão, o motivo para o operador. `passphrase` é a senha do SRT
// (de 10 a 79 bytes em UTF-8, ou vazia), que nunca pode vir dentro do endereço.
QString problem(const StreamSource &source, const QString &passphrase);

// Linha secundária do cartão: "SRT · recebe na porta 9000", "SRT · recebe em 192.168.0.10,
// porta 9000" (listener numa interface só), "RTMP · servidor.com".
QString label(const StreamSource &source);

// Para logs: só esquema, servidor e porta (sem usuário, caminho com chave nem parâmetros).
QString redacted(const QString &url);
// Para mensagens de terceiros (log da libobs e do FFmpeg, que escrevem o endereço inteiro ao
// falhar): cada endereço de stream no texto vira o `redacted` dele (chave do RTMP, token do HLS).
QString redactAll(const QString &text);

// Porta UDP local em que o input escuta (SRT listener, udp:// e rist:// sem servidor), ou -1 se
// ele não escuta. Dois inputs não abrem a mesma porta.
int listenerPort(const StreamSource &source);
// Endereço local em que o SRT listener escuta ("Escutar em"); vazio para todas as interfaces e
// para quem não escuta.
QString listenerHost(const StreamSource &source);
// Outro input Stream que já escuta na mesma porta deste (dois não abrem a mesma porta), ou nulo.
const Input *portTakenBy(const Input &input, const QList<Input> &inputs);
// A primeira porta a partir de `from` em que nenhum input escuta (novo listener, cópia) e que
// `busyElsewhere` não acusa (outro programa nela; vazio: não confere).
int freeListenerPort(int from, const QList<Input> &inputs, const std::function<bool(int)> &busyElsewhere = {});

// O mesmo endereço noutra porta (servidor, caminho e parâmetros como streamid continuam).
QString withPort(const QString &url, int port);

// SRT em modo listener: "srt://0.0.0.0:<porta>" (escuta em todas as interfaces).
QString listenerUrl(int port);
// Porta e servidor do endereço (-1 / vazio se não têm).
int portOf(const QString &url);
QString hostOf(const QString &url);

} // namespace StreamUrl
} // namespace fourclip
