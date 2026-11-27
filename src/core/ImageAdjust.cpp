#include "ImageAdjust.h"

namespace fourclip {

namespace {

double number(const QVariantMap &map, const char *key, double fallback)
{
    const QVariant value = map.value(QLatin1String(key));
    return value.isValid() ? value.toDouble() : fallback;
}

LumaKey lumaFrom(const QVariantMap &map)
{
    LumaKey luma;
    luma.enabled = map.value(QStringLiteral("enabled"), false).toBool();
    luma.threshold = int(number(map, "threshold", luma.threshold));
    luma.smoothness = int(number(map, "smoothness", luma.smoothness));
    return luma;
}

} // namespace

bool ImageAdjust::isNeutralColor() const
{
    const ImageAdjust neutral;
    return brightness == neutral.brightness && contrast == neutral.contrast && saturation == neutral.saturation
        && hue == neutral.hue && gamma == neutral.gamma;
}

QVariantMap ImageAdjust::toMap() const
{
    return {
        {QStringLiteral("brightness"), brightness},
        {QStringLiteral("contrast"), contrast},
        {QStringLiteral("saturation"), saturation},
        {QStringLiteral("hue"), hue},
        {QStringLiteral("gamma"), gamma},
        {QStringLiteral("chroma"),
         QVariantMap{
             {QStringLiteral("enabled"), chroma.enabled},
             {QStringLiteral("color"), chroma.color.name()},
             {QStringLiteral("tolerance"), chroma.tolerance},
             {QStringLiteral("smoothness"), chroma.smoothness},
         }},
        {QStringLiteral("luma"),
         QVariantMap{
             {QStringLiteral("enabled"), luma.enabled},
             {QStringLiteral("threshold"), luma.threshold},
             {QStringLiteral("smoothness"), luma.smoothness},
         }},
    };
}

ImageAdjust ImageAdjust::fromMap(const QVariantMap &map)
{
    ImageAdjust adjust;
    adjust.brightness = number(map, "brightness", adjust.brightness);
    adjust.contrast = number(map, "contrast", adjust.contrast);
    adjust.saturation = number(map, "saturation", adjust.saturation);
    adjust.hue = number(map, "hue", adjust.hue);
    adjust.gamma = number(map, "gamma", adjust.gamma);

    const QVariantMap chroma = map.value(QStringLiteral("chroma")).toMap();
    adjust.chroma.enabled = chroma.value(QStringLiteral("enabled"), false).toBool();
    const QColor color(chroma.value(QStringLiteral("color")).toString());
    if (color.isValid())
        adjust.chroma.color = color;
    adjust.chroma.tolerance = int(number(chroma, "tolerance", adjust.chroma.tolerance));
    adjust.chroma.smoothness = int(number(chroma, "smoothness", adjust.chroma.smoothness));
    adjust.luma = lumaFrom(map.value(QStringLiteral("luma")).toMap());
    return adjust;
}

} // namespace fourclip
