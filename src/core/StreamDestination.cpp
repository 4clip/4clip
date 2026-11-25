#include "StreamDestination.h"

#include <QCoreApplication>
#include <QUrl>

#include <array>
#include <utility>

namespace fourclip {

namespace {

constexpr double KbpsPerMbps = 1000.0;

// Q_DECLARE_TR_FUNCTIONS fixa o contexto: o lupdate grava o mesmo que o Text::tr() procura.
struct Text
{
    Q_DECLARE_TR_FUNCTIONS(StreamDestination)
};

template<typename Value, std::size_t Size>
using Names = std::array<std::pair<Value, QLatin1String>, Size>;

const Names<StreamDestination::Service, 3> ServiceNames{{
    {StreamDestination::Service::YouTube, QLatin1String("youtube")},
    {StreamDestination::Service::Facebook, QLatin1String("facebook")},
    {StreamDestination::Service::Custom, QLatin1String("custom")},
}};

const Names<StreamDestination::Quality, 3> QualityNames{{
    {StreamDestination::Quality::High, QLatin1String("high")},
    {StreamDestination::Quality::Medium, QLatin1String("medium")},
    {StreamDestination::Quality::Economy, QLatin1String("economy")},
}};

const Names<StreamDestination::Encoder, 2> EncoderNames{{
    {StreamDestination::Encoder::Hardware, QLatin1String("hardware")},
    {StreamDestination::Encoder::Software, QLatin1String("software")},
}};

template<typename Value, std::size_t Size>
QString nameOf(const Names<Value, Size> &names, Value value)
{
    for (const auto &[candidate, name] : names) {
        if (candidate == value)
            return name;
    }
    return {};
}

template<typename Value, std::size_t Size>
Value valueOf(const Names<Value, Size> &names, const QVariant &name, Value fallback)
{
    for (const auto &[candidate, candidateName] : names) {
        if (candidateName == name.toString())
            return candidate;
    }
    return fallback;
}

bool isRtmpUrl(const QString &url)
{
    return url.startsWith(QLatin1String("rtmp://")) || url.startsWith(QLatin1String("rtmps://"));
}

} // namespace

QString StreamDestination::effectiveServer() const
{
    switch (service) {
    case Service::YouTube: return QStringLiteral("rtmp://a.rtmp.youtube.com/live2");
    case Service::Facebook: return QStringLiteral("rtmps://live-api-s.facebook.com:443/rtmp/");
    case Service::Custom: return server.trimmed();
    }
    return {};
}

StreamDestination::Profile StreamDestination::profile() const
{
    switch (quality) {
    case Quality::High: return {1920, 1080, 6000};
    case Quality::Medium: return {1280, 720, 3500};
    case Quality::Economy: return {854, 480, 1500};
    }
    return {};
}

double StreamDestination::megabits() const
{
    return (profile().videoKbps + audioKbps) / KbpsPerMbps;
}

QString StreamDestination::problem(bool hasKey) const
{
    if (service == Service::Custom && !isRtmpUrl(effectiveServer()))
        return Text::tr("Informe a URL do servidor, começando com rtmp:// ou rtmps://.");
    if (!hasKey)
        return Text::tr("Falta a chave de transmissão.");
    return {};
}

QString StreamDestination::cleanWatchUrl(const QString &text)
{
    const QString trimmed = text.trimmed();
    if (trimmed.isEmpty() || trimmed.size() > MaxWatchUrlLength)
        return {};
    const QUrl url(trimmed, QUrl::StrictMode);
    const bool web = url.scheme() == QLatin1String("http") || url.scheme() == QLatin1String("https");
    return url.isValid() && web && !url.host().isEmpty() ? trimmed : QString();
}

QVariantMap StreamDestination::toMap() const
{
    return {
        {QStringLiteral("id"), id},
        {QStringLiteral("enabled"), enabled},
        {QStringLiteral("service"), nameOf(ServiceNames, service)},
        {QStringLiteral("server"), server},
        {QStringLiteral("quality"), nameOf(QualityNames, quality)},
        {QStringLiteral("encoder"), nameOf(EncoderNames, encoder)},
        {QStringLiteral("audioKbps"), audioKbps},
        {QStringLiteral("audioMix"), audioMix},
        {QStringLiteral("watchUrl"), watchUrl},
    };
}

StreamDestination StreamDestination::fromMap(const QVariantMap &map)
{
    StreamDestination destination;
    destination.id = map.value(QStringLiteral("id")).toString();
    destination.enabled = map.value(QStringLiteral("enabled"), true).toBool();
    destination.service = valueOf(ServiceNames, map.value(QStringLiteral("service")), destination.service);
    destination.server = map.value(QStringLiteral("server")).toString();
    destination.quality = valueOf(QualityNames, map.value(QStringLiteral("quality")), destination.quality);
    destination.encoder = valueOf(EncoderNames, map.value(QStringLiteral("encoder")), destination.encoder);
    destination.audioKbps = map.value(QStringLiteral("audioKbps"), DefaultAudioKbps).toInt();
    const int mix = map.value(QStringLiteral("audioMix"), AudioMixes::Master).toInt();
    destination.audioMix = AudioMixes::isValid(mix) ? mix : AudioMixes::Master;
    destination.watchUrl = cleanWatchUrl(map.value(QStringLiteral("watchUrl")).toString());
    return destination;
}

} // namespace fourclip
