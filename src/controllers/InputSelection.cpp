#include "InputSelection.h"

#include "GridReorder.h"
#include "InputModel.h"

#include <QAbstractItemModel>
#include <QVariantMap>

#include <algorithm>

namespace fourclip {

InputSelection::InputSelection(QObject *parent)
    : QObject(parent)
{
}

void InputSelection::setInputs(InputModel *inputs)
{
    if (m_inputs == inputs)
        return;
    if (m_inputs)
        disconnect(m_inputs, nullptr, this, nullptr);
    m_inputs = inputs;
    // Outro preset aberto: os ids se repetem entre projetos, a seleção não vale mais.
    if (m_inputs)
        connect(m_inputs, &QAbstractItemModel::modelReset, this, &InputSelection::clear);
    emit inputsChanged();
}

void InputSelection::setVisible(QAbstractItemModel *visible)
{
    if (m_visible == visible)
        return;
    if (m_visible)
        disconnect(m_visible, nullptr, this, nullptr);
    m_visible = visible;
    if (m_visible) {
        // Filtro (aba, busca) e remoção de inputs chegam como linhas removidas ou reset.
        connect(m_visible, &QAbstractItemModel::rowsRemoved, this, &InputSelection::keepVisibleOnly);
        connect(m_visible, &QAbstractItemModel::modelReset, this, &InputSelection::keepVisibleOnly);
        connect(m_visible, &QAbstractItemModel::layoutChanged, this, &InputSelection::keepVisibleOnly);
    }
    keepVisibleOnly();
    emit visibleChanged();
}

void InputSelection::setAnchor(int inputId)
{
    clear();
    if (visibleIds().contains(inputId))
        m_anchor = inputId;
}

void InputSelection::toggle(int inputId)
{
    if (!visibleIds().contains(inputId))
        return;
    QList<InputId> ids = m_ids;
    if (!ids.removeOne(inputId))
        ids.append(inputId);
    m_anchor = inputId;
    setIds(ids);
}

void InputSelection::extendTo(int inputId)
{
    const QList<InputId> visible = visibleIds();
    const int to = int(visible.indexOf(inputId));
    if (to < 0)
        return;
    const int anchor = int(visible.indexOf(m_anchor));
    const int from = anchor < 0 ? to : anchor;
    const int first = std::min(from, to);
    setIds(visible.mid(first, std::max(from, to) - first + 1));
    m_anchor = visible.at(from);
}

void InputSelection::clear()
{
    m_anchor = NoInput;
    setIds({});
}

QList<int> InputSelection::dragged(int inputId) const
{
    if (!m_ids.contains(inputId))
        return visibleIds().contains(inputId) ? QList<int>{inputId} : QList<int>{};
    QList<int> ordered;
    for (InputId id : visibleIds()) {
        if (m_ids.contains(id))
            ordered.append(id);
    }
    return ordered;
}

QVariantList InputSelection::reorderSteps(const QList<int> &moving, int dropIndex) const
{
    QVariantList steps;
    const GridReorder reorder(gridIds(), visibleIds());
    for (const GridMove &move : reorder.plan(moving, dropIndex))
        steps.append(QVariantMap{{QStringLiteral("inputId"), move.input}, {QStringLiteral("position"), move.position}});
    return steps;
}

QList<InputId> InputSelection::visibleIds() const
{
    QList<InputId> ids;
    if (!m_visible)
        return ids;
    const int role = m_visible->roleNames().key(QByteArrayLiteral("inputId"), -1);
    for (int row = 0; row < m_visible->rowCount(); ++row)
        ids.append(m_visible->index(row, 0).data(role).toInt());
    return ids;
}

QList<InputId> InputSelection::gridIds() const
{
    QList<InputId> ids;
    if (m_inputs) {
        for (const Input &input : m_inputs->inputs())
            ids.append(input.id);
    }
    return ids;
}

void InputSelection::setIds(QList<InputId> ids)
{
    if (ids == m_ids)
        return;
    m_ids = std::move(ids);
    emit changed();
}

void InputSelection::keepVisibleOnly()
{
    const QList<InputId> visible = visibleIds();
    QList<InputId> kept;
    for (InputId id : m_ids) {
        if (visible.contains(id))
            kept.append(id);
    }
    if (!visible.contains(m_anchor))
        m_anchor = NoInput;
    setIds(kept);
}

} // namespace fourclip
