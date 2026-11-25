#include "ScoreboardLook.h"

#include <array>
#include <utility>

namespace fourclip::placar {

namespace {

using Corner = ScoreboardLook::Corner;

constexpr std::array<std::pair<Corner, const char *>, 3> CornerTable {{
    {Corner::TopLeft, "topLeft"},
    {Corner::TopCenter, "topCenter"},
    {Corner::TopRight, "topRight"},
}};

} // namespace

QVariantMap ScoreboardLook::toMap() const
{
    return {
        {QStringLiteral("layout"), layoutKey(layout)},
        {QStringLiteral("corner"), cornerKey(corner)},
    };
}

ScoreboardLook ScoreboardLook::fromMap(const QVariantMap &map)
{
    ScoreboardLook look;
    look.layout = layoutOf(map.value(QStringLiteral("layout")).toString()).value_or(look.layout);
    look.corner = cornerOf(map.value(QStringLiteral("corner")).toString()).value_or(look.corner);
    return look;
}

QString ScoreboardLook::layoutKey(Layout value)
{
    return value == Layout::FullScreen ? QStringLiteral("full") : QStringLiteral("bar");
}

std::optional<ScoreboardLook::Layout> ScoreboardLook::layoutOf(const QString &text)
{
    if (text == QLatin1String("bar"))
        return Layout::Bar;
    if (text == QLatin1String("full"))
        return Layout::FullScreen;
    return std::nullopt;
}

QString ScoreboardLook::cornerKey(Corner value)
{
    for (const auto &[candidate, name] : CornerTable) {
        if (candidate == value)
            return QString::fromLatin1(name);
    }
    return QString::fromLatin1(CornerTable.front().second);
}

std::optional<ScoreboardLook::Corner> ScoreboardLook::cornerOf(const QString &text)
{
    for (const auto &[candidate, name] : CornerTable) {
        if (text == QLatin1String(name))
            return candidate;
    }
    return std::nullopt;
}

} // namespace fourclip::placar
