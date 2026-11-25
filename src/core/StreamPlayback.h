#pragma once

#include "Input.h"
#include "StreamSource.h"

#include <QString>

namespace fourclip {

// O que o motor precisa para abrir um input Stream, já montado a partir do Input: endereço com
// os parâmetros do SRT, formato, opções do FFmpeg (a senha vai aqui, nunca no endereço, porque o
// endereço aparece em logs da libobs), espera entre tentativas e buffer. Domínio puro, testado sem
// a libobs; o ObsEngine só copia estes campos para o ffmpeg_source.
//
// "Reconectar sozinho" desligado não muda a espera: até o primeiro quadro a fonte continua
// tentando (o outro lado ainda não começou, ou a porta ainda está sendo solta), e só depois de
// cair o motor para de tentar (`stopsWhenLost`). "Reconectar" nas propriedades refaz a fonte.
struct StreamPlayback
{
    static constexpr int LowLatencyBufferMb = 1;
    static constexpr int StableBufferMb = 4;
    // Protocolos sobre TCP (RTMP, RTSP, HTTP/HLS): sem limite, uma conexão que some sem aviso
    // (Wi-Fi, NAT) deixaria a leitura parada para sempre e a fonte nunca tentaria de novo. O SRT
    // já tem o próprio limite (5 s sem nada do outro lado).
    static constexpr qint64 NetworkTimeoutUs = 10'000'000;

    QString url;
    QString inputFormat;   // "mpegts" para SRT, RIST e UDP; vazio = o FFmpeg descobre
    QString ffmpegOptions; // "chave=valor" separados por espaço (av_dict_parse_string)
    int reconnectDelaySec = StreamSource::DefaultRetrySec;
    int bufferingMb = StableBufferMb;
    bool stopsWhenLost = false;

    static StreamPlayback from(const Input &input);

    // SRT: "mode" e "latency" (em microssegundos, como o libsrt do FFmpeg pede) no endereço;
    // os que o operador já tinha posto (streamid...) continuam.
    static QString srtUrl(const StreamSource &source);
    // "passphrase=<senha>" com os caracteres especiais escapados para o av_get_token do FFmpeg.
    static QString passphraseOption(const QString &passphrase);
};

} // namespace fourclip
