#include "StreamSource.h"

#include "SrtAddress.h"
#include "StreamUrl.h"

#include <algorithm>

namespace fourclip {

namespace {

const QString UrlKey = QStringLiteral("url");
const QString SrtModeKey = QStringLiteral("srtMode");
const QString LatencyKey = QStringLiteral("latencyMs");
const QString ReconnectKey = QStringLiteral("reconnect");
const QString RetryKey = QStringLiteral("retrySec");
const QString BufferingKey = QStringLiteral("buffering");
const QString SecretIdKey = QStringLiteral("secretId");
const QString ReceiveAudioKey = QStringLiteral("receiveAudio");

const QString Caller = QStringLiteral("caller");
const QString Listener = QStringLiteral("listener");
const QString LowLatency = QStringLiteral("lowLatency");
const QString Stable = QStringLiteral("stable");

int validRetry(int seconds)
{
    const auto &choices = StreamSource::RetryChoicesSec;
    return std::find(choices.cbegin(), choices.cend(), seconds) != choices.cend() ? seconds
                                                                                  : StreamSource::DefaultRetrySec;
}

} // namespace

StreamSource StreamSource::listenerDefault()
{
    StreamSource source;
    source.url = StreamUrl::listenerUrl(DefaultListenerPort);
    return source;
}

StreamSource StreamSource::fromSettings(const QVariantMap &settings)
{
    StreamSource source;
    source.url = settings.value(UrlKey).toString().trimmed();
    source.srtMode = settings.value(SrtModeKey).toString() == Caller ? SrtMode::Caller : SrtMode::Listener;
    source.latencyMs = std::clamp(settings.value(LatencyKey, DefaultLatencyMs).toInt(), MinLatencyMs, MaxLatencyMs);
    source.reconnect = settings.value(ReconnectKey, true).toBool();
    source.retrySec = validRetry(settings.value(RetryKey, DefaultRetrySec).toInt());
    source.buffering = settings.value(BufferingKey).toString() == LowLatency ? Buffering::LowLatency : Buffering::Stable;
    source.receiveAudio = settings.value(ReceiveAudioKey, true).toBool();
    source.secretId = settings.value(SecretIdKey).toString();
    return source;
}

QVariantMap StreamSource::toSettings() const
{
    QVariantMap settings{
        {UrlKey, url},
        {SrtModeKey, srtMode == SrtMode::Caller ? Caller : Listener},
        {LatencyKey, latencyMs},
        {ReconnectKey, reconnect},
        {RetryKey, retrySec},
        {BufferingKey, buffering == Buffering::LowLatency ? LowLatency : Stable},
        {ReceiveAudioKey, receiveAudio},
    };
    if (!secretId.isEmpty())
        settings.insert(SecretIdKey, secretId);
    return settings;
}

void StreamSource::setPastedUrl(const QString &pasted)
{
    url = pasted.trimmed();
    if (StreamUrl::protocolOf(url) == StreamUrl::Protocol::Srt)
        srtMode = SrtAddress::modeOf(url);
}

QVariantMap StreamSource::connectionSettings(QVariantMap settings)
{
    settings.remove(ReceiveAudioKey);
    return settings;
}

bool StreamSource::receiveAudioChanged(const QVariantMap &before, const QVariantMap &after)
{
    return fromSettings(before).receiveAudio != fromSettings(after).receiveAudio;
}

} // namespace fourclip
