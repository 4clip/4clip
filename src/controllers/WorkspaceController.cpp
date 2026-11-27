#include "WorkspaceController.h"

#include <cmath>

namespace fourclip {

WorkspaceController::WorkspaceController(QObject *parent)
    : QObject(parent)
{
}

void WorkspaceController::reset(const WorkspaceLayout &layout)
{
    WorkspaceLayout clean;
    clean.topFraction = WorkspaceLayout::clampTop(layout.topFraction);
    clean.mixerFraction = WorkspaceLayout::clampMixer(layout.mixerFraction);
    clean.playlistDock = layout.playlistDock;
    apply(clean);
}

void WorkspaceController::setPlaylistDock(const QString &dock)
{
    WorkspaceLayout layout = m_layout;
    layout.playlistDock = WorkspaceLayout::dockFromName(dock);
    apply(layout);
}

void WorkspaceController::togglePlaylistDock()
{
    using Dock = WorkspaceLayout::PlaylistDock;
    WorkspaceLayout layout = m_layout;
    layout.playlistDock = layout.playlistDock == Dock::Hidden ? Dock::Open : Dock::Hidden;
    apply(layout);
}

void WorkspaceController::setTopFraction(double fraction)
{
    WorkspaceLayout layout = m_layout;
    layout.topFraction = WorkspaceLayout::clampTop(fraction);
    apply(layout);
}

void WorkspaceController::setMixerFraction(double fraction)
{
    WorkspaceLayout layout = m_layout;
    layout.mixerFraction = WorkspaceLayout::clampMixer(fraction);
    apply(layout);
}

void WorkspaceController::topReleased(double sizeAtPress, double size, double total, double nowMs, int doubleClickMs)
{
    switch (classify(sizeAtPress, size, nowMs, doubleClickMs, m_lastTopClickMs)) {
    case Release::Moved: setTopFraction(total > 0.0 ? size / total : WorkspaceLayout::Auto); return;
    case Release::DoubleClick: resetTop(); return;
    case Release::Click: return;
    }
}

void WorkspaceController::mixerReleased(double sizeAtPress, double size, double total, double nowMs, int doubleClickMs)
{
    switch (classify(sizeAtPress, size, nowMs, doubleClickMs, m_lastMixerClickMs)) {
    case Release::Moved: setMixerFraction(total > 0.0 ? size / total : WorkspaceLayout::Auto); return;
    case Release::DoubleClick: resetMixer(); return;
    case Release::Click: return;
    }
}

WorkspaceController::Release WorkspaceController::classify(double sizeAtPress, double size, double nowMs,
                                                           int doubleClickMs, double &lastClickMs) const
{
    if (std::abs(size - sizeAtPress) > MovedThresholdPx) {
        lastClickMs = -1.0;
        return Release::Moved;
    }
    const bool second = lastClickMs >= 0.0 && nowMs - lastClickMs <= doubleClickMs;
    lastClickMs = second ? -1.0 : nowMs;
    return second ? Release::DoubleClick : Release::Click;
}

double WorkspaceController::topHeight(double totalHeight, double wantedHeight) const
{
    if (m_layout.topFraction < 0.0)
        return WorkspaceLayout::autoTopHeight(totalHeight, wantedHeight);
    return totalHeight * m_layout.topFraction;
}

double WorkspaceController::mixerWidth(double totalWidth, double autoWidth) const
{
    return m_layout.mixerFraction < 0.0 ? autoWidth : totalWidth * m_layout.mixerFraction;
}

void WorkspaceController::apply(const WorkspaceLayout &layout)
{
    if (layout == m_layout)
        return;
    m_layout = layout;
    emit changed();
}

} // namespace fourclip
