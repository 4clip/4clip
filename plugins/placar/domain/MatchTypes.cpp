#include "MatchTypes.h"

namespace airo::placar {

QString sideKey(Side side)
{
    return side == Side::Home ? QStringLiteral("home") : QStringLiteral("away");
}

std::optional<Side> sideOf(const QString &key)
{
    if (key == QLatin1String("home"))
        return Side::Home;
    if (key == QLatin1String("away"))
        return Side::Away;
    return std::nullopt;
}

} // namespace airo::placar
