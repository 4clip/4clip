#include "BrowserSource.h"

#include <algorithm>

namespace fourclip {

namespace {

const QString UrlKey = QStringLiteral("url");
const QString WidthKey = QStringLiteral("width");
const QString HeightKey = QStringLiteral("height");
const QString FpsKey = QStringLiteral("fps");
const QString ZoomKey = QStringLiteral("zoom");
const QString TransparentKey = QStringLiteral("transparent");
const QString CssKey = QStringLiteral("css");
const QString PageAudioKey = QStringLiteral("pageAudio");
const QString ReloadOnAirKey = QStringLiteral("reloadOnAir");
const QString StopOffAirKey = QStringLiteral("stopOffAir");
const QString InteractKey = QStringLiteral("interact");

template<std::size_t Count>
int oneOf(int value, const std::array<int, Count> &choices, int fallback)
{
    return std::find(choices.cbegin(), choices.cend(), value) != choices.cend() ? value : fallback;
}

int side(const QVariantMap &settings, const QString &key, int fallback)
{
    return std::clamp(settings.value(key, fallback).toInt(), BrowserSource::MinSide, BrowserSource::MaxSide);
}

} // namespace

BrowserSource BrowserSource::fromSettings(const QVariantMap &settings)
{
    BrowserSource source;
    source.url = settings.value(UrlKey).toString().trimmed();
    source.size = QSize(side(settings, WidthKey, DefaultSize.width()), side(settings, HeightKey, DefaultSize.height()));
    source.fps = oneOf(settings.value(FpsKey, DefaultFps).toInt(), FpsChoices, DefaultFps);
    source.zoomPercent = oneOf(settings.value(ZoomKey, DefaultZoomPercent).toInt(), ZoomChoicesPercent,
                               DefaultZoomPercent);
    source.transparent = settings.value(TransparentKey, true).toBool();
    source.css = settings.value(CssKey).toString();
    source.pageAudio = settings.value(PageAudioKey, false).toBool();
    source.reloadOnAir = settings.value(ReloadOnAirKey, false).toBool();
    source.stopOffAir = settings.value(StopOffAirKey, false).toBool();
    source.interact = settings.value(InteractKey, false).toBool();
    return source;
}

QVariantMap BrowserSource::toSettings() const
{
    return {
        {UrlKey, url},
        {WidthKey, size.width()},
        {HeightKey, size.height()},
        {FpsKey, fps},
        {ZoomKey, zoomPercent},
        {TransparentKey, transparent},
        {CssKey, css},
        {PageAudioKey, pageAudio},
        {ReloadOnAirKey, reloadOnAir},
        {StopOffAirKey, stopOffAir},
        {InteractKey, interact},
    };
}

QVariantMap BrowserSource::engineSettings(QVariantMap settings)
{
    settings.remove(InteractKey);
    return settings;
}

} // namespace fourclip
