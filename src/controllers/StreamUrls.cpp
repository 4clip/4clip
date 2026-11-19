#include "StreamUrls.h"

#include "SrtAddress.h"
#include "StreamPlayback.h"
#include "StreamSource.h"
#include "StreamUrl.h"

#include <QNetworkInterface>

#include <algorithm>

namespace take {

namespace {

bool isPrivate(const QHostAddress &address)
{
    static const QList<QPair<QHostAddress, int>> privateRanges{
        QHostAddress::parseSubnet(QStringLiteral("192.168.0.0/16")),
        QHostAddress::parseSubnet(QStringLiteral("10.0.0.0/8")),
        QHostAddress::parseSubnet(QStringLiteral("172.16.0.0/12")),
    };
    return std::any_of(privateRanges.cbegin(), privateRanges.cend(),
                       [&address](const auto &range) { return address.isInSubnet(range); });
}

bool isLanAddress(const StreamUrls::LanCandidate &candidate)
{
    const QHostAddress &address = candidate.address;
    return candidate.usable && address.protocol() == QAbstractSocket::IPv4Protocol && !address.isLoopback()
        && !address.isLinkLocal();
}

QList<StreamUrls::LanCandidate> systemCandidates()
{
    QList<StreamUrls::LanCandidate> candidates;
    for (const QNetworkInterface &interface : QNetworkInterface::allInterfaces()) {
        const auto flags = interface.flags();
        const bool usable = flags.testFlag(QNetworkInterface::IsUp) && flags.testFlag(QNetworkInterface::IsRunning)
                         && !flags.testFlag(QNetworkInterface::IsLoopBack)
                         && !flags.testFlag(QNetworkInterface::IsPointToPoint);
        for (const QNetworkAddressEntry &entry : interface.addressEntries())
            candidates.append({interface.humanReadableName(), entry.ip(), usable});
    }
    return candidates;
}

} // namespace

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

QVariantList StreamUrls::localAddresses() const
{
    return rank(systemCandidates());
}

QVariantList StreamUrls::rank(const QList<LanCandidate> &candidates)
{
    QList<LanCandidate> lan;
    std::copy_if(candidates.cbegin(), candidates.cend(), std::back_inserter(lan), isLanAddress);
    std::stable_partition(lan.begin(), lan.end(), [](const LanCandidate &each) { return isPrivate(each.address); });
    QVariantList result;
    for (const LanCandidate &each : lan) {
        result.append(QVariantMap{{QStringLiteral("name"), each.interfaceName},
                                  {QStringLiteral("address"), each.address.toString()}});
    }
    return result;
}

} // namespace take
