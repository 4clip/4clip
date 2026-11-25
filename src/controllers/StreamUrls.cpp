#include "StreamUrls.h"

#include "LocalNetworks.h"
#include "SrtAddress.h"
#include "StreamPlayback.h"
#include "StreamSource.h"
#include "StreamUrl.h"

namespace fourclip {

int StreamUrls::minLatencyMs() const
{
    return StreamSource::MinLatencyMs;
}

int StreamUrls::maxLatencyMs() const
{
    return StreamSource::MaxLatencyMs;
}

int StreamUrls::defaultLatencyMs() const
{
    return StreamSource::DefaultLatencyMs;
}

QVariantList StreamUrls::retryChoices() const
{
    QVariantList choices;
    for (int seconds : StreamSource::RetryChoicesSec)
        choices.append(seconds);
    return choices;
}

int StreamUrls::defaultRetrySec() const
{
    return StreamSource::DefaultRetrySec;
}

QString StreamUrls::protocolName(const QString &url) const
{
    return StreamUrl::protocolName(url);
}

int StreamUrls::portOf(const QString &url) const
{
    return StreamUrl::portOf(url);
}

QString StreamUrls::hostOf(const QString &url) const
{
    return StreamUrl::hostOf(url);
}

QString StreamUrls::listenerUrl(int port) const
{
    return StreamUrl::listenerUrl(port);
}

QString StreamUrls::withHost(const QString &url, const QString &hostText) const
{
    return SrtAddress::withHost(url, hostText);
}

QString StreamUrls::withPort(const QString &url, int port) const
{
    return SrtAddress::withPort(url, port);
}

QString StreamUrls::forMode(const QString &url, const QString &mode) const
{
    const bool listener = mode == QLatin1String("listener");
    return SrtAddress::forMode(url, listener ? StreamSource::SrtMode::Listener : StreamSource::SrtMode::Caller);
}

QString StreamUrls::streamIdOf(const QString &url) const
{
    return SrtAddress::streamIdOf(url);
}

QString StreamUrls::withStreamId(const QString &url, const QString &streamId) const
{
    return SrtAddress::withStreamId(url, streamId);
}

QVariantMap StreamUrls::withPastedUrl(const QVariantMap &settings, const QString &url) const
{
    StreamSource source = StreamSource::fromSettings(settings);
    source.setPastedUrl(url);
    QVariantMap result = settings;
    result.insert(source.toSettings());
    return result;
}

QString StreamUrls::senderUrl(const QString &host, const QString &listenerUrl, int latencyMs) const
{
    StreamSource source;
    source.url = SrtAddress::withHost(listenerUrl, host);
    source.srtMode = StreamSource::SrtMode::Caller; // quem envia chama este computador
    source.latencyMs = latencyMs;
    return StreamPlayback::srtUrl(source);
}

QString StreamUrls::listenHostOf(const QString &url) const
{
    return SrtAddress::listenHostOf(url);
}

QString StreamUrls::withListenHost(const QString &url, const QString &host) const
{
    return SrtAddress::withListenHost(url, host);
}

QVariantList StreamUrls::listenChoices(const QString &url) const
{
    return LocalNetworks::listenChoices(LocalNetworks::current(), SrtAddress::listenHostOf(url));
}

QVariantList StreamUrls::senderAddresses(const QString &url) const
{
    return LocalNetworks::forListenHost(LocalNetworks::current(), SrtAddress::listenHostOf(url));
}

} // namespace fourclip
