#include "TeamColors.h"

#include <array>
#include <utility>

namespace fourclip::placar::TeamColors {

namespace {

constexpr std::array<std::pair<const char *, QRgb>, 12> ColorTable {{
    {"red", 0xD92D20},
    {"blue", 0x1D4ED8},
    {"green", 0x15803D},
    {"yellow", 0xEAB308},
    {"orange", 0xEA580C},
    {"purple", 0x7E22CE},
    {"maroon", 0x7F1D1D},
    {"sky", 0x38BDF8},
    {"pink", 0xDB2777},
    {"black", 0x111827},
    {"white", 0xF3F4F6},
    {"gray", 0x6B7280},
}};

// Acima disso a cor é clara e pede texto preto (luminância aproximada, 0 a 1).
constexpr double LightLuminance = 0.55;

} // namespace

QList<TeamColor> all()
{
    QList<TeamColor> colors;
    for (const auto &[name, rgb] : ColorTable)
        colors.append(TeamColor {QString::fromLatin1(name), QColor::fromRgb(rgb)});
    return colors;
}

QColor colorOf(const QString &key)
{
    for (const auto &[name, rgb] : ColorTable) {
        if (key == QLatin1String(name))
            return QColor::fromRgb(rgb);
    }
    return {};
}

QString keyOf(const QColor &color)
{
    for (const auto &[name, rgb] : ColorTable) {
        if (color.isValid() && color.rgb() == QColor::fromRgb(rgb).rgb())
            return QString::fromLatin1(name);
    }
    return {};
}

QColor defaultFor(Side side)
{
    return colorOf(side == Side::Home ? QStringLiteral("red") : QStringLiteral("blue"));
}

QColor textOn(const QColor &background)
{
    const double luminance
        = (0.299 * background.red() + 0.587 * background.green() + 0.114 * background.blue()) / 255.0;
    return luminance > LightLuminance ? QColor(Qt::black) : QColor(Qt::white);
}

} // namespace fourclip::placar::TeamColors
