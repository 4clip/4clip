#include "GridReorder.h"

#include <algorithm>

namespace fourclip {

GridReorder::GridReorder(QList<InputId> all, const QList<InputId> &visible)
    : m_all(std::move(all))
{
    // Só conta o que existe na grade: ids desconhecidos vindos do QML são ignorados.
    for (InputId id : visible) {
        if (m_all.contains(id))
            m_visible.append(id);
    }
}

QList<GridMove> GridReorder::plan(const QList<InputId> &moving, int dropIndex) const
{
    const QList<InputId> ordered = inGridOrder(moving);
    const Anchor anchor = anchorFor(ordered, dropIndex);
    if (ordered.isEmpty() || anchor.input == NoInput)
        return {};

    QList<InputId> current = m_all;
    QList<GridMove> moves;
    InputId previous = NoInput;
    for (InputId id : ordered) {
        const int from = int(current.indexOf(id));
        current.removeAt(from);
        const InputId reference = previous != NoInput ? previous : anchor.input;
        const bool after = previous != NoInput || anchor.after;
        const int to = int(current.indexOf(reference)) + (after ? 1 : 0);
        current.insert(to, id);
        if (from != to)
            moves.append({id, to});
        previous = id;
    }
    return moves;
}

GridReorder::Anchor GridReorder::anchorFor(const QList<InputId> &moving, int dropIndex) const
{
    const int start = std::clamp(dropIndex, 0, int(m_visible.size()));
    for (int i = start; i < m_visible.size(); ++i) {
        if (!moving.contains(m_visible.at(i)))
            return {m_visible.at(i), false};
    }
    for (int i = start - 1; i >= 0; --i) {
        if (!moving.contains(m_visible.at(i)))
            return {m_visible.at(i), true};
    }
    return {};
}

QList<InputId> GridReorder::inGridOrder(const QList<InputId> &moving) const
{
    QList<InputId> ordered;
    for (InputId id : m_all) {
        if (moving.contains(id))
            ordered.append(id);
    }
    return ordered;
}

} // namespace fourclip
