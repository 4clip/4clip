#include "WorkspaceLayout.h"

#include <algorithm>
#include <cmath>

namespace fourclip {

namespace {

double clampOrAuto(double fraction, double low, double high)
{
    if (!std::isfinite(fraction) || fraction < 0.0)
        return WorkspaceLayout::Auto;
    return std::clamp(fraction, low, high);
}

} // namespace

double WorkspaceLayout::autoTopHeight(double totalHeight, double wantedHeight)
{
    if (totalHeight <= 0.0)
        return 0.0;
    const double minGrid = std::max(AutoMinGridPixels, totalHeight * AutoMinGridFraction);
    const double maxTop = std::max(totalHeight * MinTopFraction, totalHeight - minGrid);
    return std::clamp(wantedHeight, totalHeight * MinTopFraction, maxTop);
}

double WorkspaceLayout::clampTop(double fraction)
{
    return clampOrAuto(fraction, MinTopFraction, MaxTopFraction);
}

double WorkspaceLayout::clampMixer(double fraction)
{
    return clampOrAuto(fraction, MinMixerFraction, MaxMixerFraction);
}

QString WorkspaceLayout::dockName(PlaylistDock dock)
{
    switch (dock) {
    case PlaylistDock::Open: return QStringLiteral("open");
    case PlaylistDock::Compact: return QStringLiteral("compact");
    case PlaylistDock::Hidden: break;
    }
    return QStringLiteral("hidden");
}

WorkspaceLayout::PlaylistDock WorkspaceLayout::dockFromName(const QString &name)
{
    if (name == dockName(PlaylistDock::Open))
        return PlaylistDock::Open;
    if (name == dockName(PlaylistDock::Compact))
        return PlaylistDock::Compact;
    return PlaylistDock::Hidden;
}

QVariantMap WorkspaceLayout::toMap() const
{
    return {{QStringLiteral("topFraction"), topFraction},
            {QStringLiteral("mixerFraction"), mixerFraction},
            {QStringLiteral("playlistDock"), dockName(playlistDock)}};
}

WorkspaceLayout WorkspaceLayout::fromMap(const QVariantMap &map)
{
    WorkspaceLayout layout;
    layout.topFraction = clampTop(map.value(QStringLiteral("topFraction"), Auto).toDouble());
    layout.mixerFraction = clampMixer(map.value(QStringLiteral("mixerFraction"), Auto).toDouble());
    layout.playlistDock = dockFromName(map.value(QStringLiteral("playlistDock")).toString());
    return layout;
}

} // namespace fourclip
