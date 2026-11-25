#include "StreamPlayback.h"

#include "StreamUrl.h"

#include <QUrl>
#include <QStringList>
#include <QUrlQuery>

namespace fourclip {

namespace {

constexpr int MicrosecondsPerMs = 1000;

// Carregam MPEG-TS por convenção: dizer o formato poupa a sondagem do FFmpeg ao conectar.
bool carriesTransportStream(StreamUrl::Protocol protocol)
{
    return protocol == StreamUrl::Protocol::Srt || protocol == StreamUrl::Protocol::Rist
        || protocol == StreamUrl::Protocol::Udp;
}

// Opção de tempo limite de leitura do FFmpeg para o protocolo (o RTSP tem a própria).
QString timeoutOption(StreamUrl::Protocol protocol)
{
    const QString value = QString::number(StreamPlayback::NetworkTimeoutUs);
    switch (protocol) {
    case StreamUrl::Protocol::Rtmp:
    case StreamUrl::Protocol::Http: return QStringLiteral("rw_timeout=") + value;
    case StreamUrl::Protocol::Rtsp: return QStringLiteral("timeout=") + value;
    default: return {};
    }
}

QString joinOptions(const QStringList &options)
{
    QStringList present = options;
    present.removeAll(QString());
    return present.join(QLatin1Char(' '));
}

} // namespace

StreamPlayback StreamPlayback::from(const Input &input)
{
    const StreamSource source = StreamSource::fromSettings(input.settings);
    const StreamUrl::Protocol protocol = StreamUrl::protocolOf(source.url);
    const bool srt = protocol == StreamUrl::Protocol::Srt;

    StreamPlayback playback;
    playback.url = srt ? srtUrl(source) : source.url;
    playback.inputFormat = carriesTransportStream(protocol) ? QStringLiteral("mpegts") : QString();
    playback.ffmpegOptions = joinOptions({srt ? passphraseOption(input.secret) : QString(), timeoutOption(protocol)});
    playback.reconnectDelaySec = source.retrySec;
    playback.stopsWhenLost = !source.reconnect;
    playback.bufferingMb = source.buffering == StreamSource::Buffering::LowLatency ? LowLatencyBufferMb : StableBufferMb;
    return playback;
}

QString StreamPlayback::srtUrl(const StreamSource &source)
{
    QUrl address(source.url);
    const bool listener = source.srtMode == StreamSource::SrtMode::Listener;
    if (listener && address.host().isEmpty())
        address.setHost(QStringLiteral("0.0.0.0"));

    QUrlQuery query(address);
    for (const char *key : {"mode", "latency", "passphrase"})
        query.removeAllQueryItems(QString::fromLatin1(key));
    query.addQueryItem(QStringLiteral("mode"), listener ? QStringLiteral("listener") : QStringLiteral("caller"));
    query.addQueryItem(QStringLiteral("latency"), QString::number(qint64(source.latencyMs) * MicrosecondsPerMs));
    address.setQuery(query);
    return address.toString(QUrl::FullyEncoded);
}

QString StreamPlayback::passphraseOption(const QString &passphrase)
{
    if (passphrase.isEmpty())
        return {};
    QString escaped;
    for (QChar each : passphrase) {
        // av_get_token: barra invertida escapa o próximo caractere; aspas simples, '=' e espaço
        // separariam a opção.
        if (each == QLatin1Char('\\') || each == QLatin1Char('\'') || each == QLatin1Char('=') || each.isSpace())
            escaped.append(QLatin1Char('\\'));
        escaped.append(each);
    }
    return QStringLiteral("passphrase=") + escaped;
}

} // namespace fourclip
