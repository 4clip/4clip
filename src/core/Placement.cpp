#include "Placement.h"

namespace take {

namespace {

double number(const QVariantMap &map, const char *key, double fallback)
{
    const QVariant value = map.value(QLatin1String(key));
    return value.isValid() ? value.toDouble() : fallback;
}

} // namespace

QVariantMap Placement::toMap() const
{
    return {
        {QStringLiteral("zoom"), zoom},
        {QStringLiteral("panX"), panX},
        {QStringLiteral("panY"), panY},
        {QStringLiteral("rotation"), rotation},
        {QStringLiteral("crop"),
         QVariantMap{
             {QStringLiteral("left"), crop.left},
             {QStringLiteral("top"), crop.top},
             {QStringLiteral("right"), crop.right},
             {QStringLiteral("bottom"), crop.bottom},
         }},
    };
}

Placement Placement::fromMap(const QVariantMap &map)
{
    Placement placement;
    placement.zoom = number(map, "zoom", placement.zoom);
    placement.panX = number(map, "panX", placement.panX);
    placement.panY = number(map, "panY", placement.panY);
    placement.rotation = number(map, "rotation", placement.rotation);

    const QVariantMap crop = map.value(QStringLiteral("crop")).toMap();
    placement.crop.left = int(number(crop, "left", 0));
    placement.crop.top = int(number(crop, "top", 0));
    placement.crop.right = int(number(crop, "right", 0));
    placement.crop.bottom = int(number(crop, "bottom", 0));
    return placement;
}

} // namespace take
