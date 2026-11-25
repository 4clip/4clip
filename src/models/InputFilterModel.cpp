#include "InputFilterModel.h"

#include "InputModel.h"
#include "SmartTabs.h"

#include <utility>

namespace fourclip {

InputFilterModel::InputFilterModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
}

template<typename Change>
void InputFilterModel::applyFilterChange(Change &&change)
{
    // Qt 6.10 trocou invalidateFilter() pelo par begin/endFilterChange().
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    beginFilterChange();
    std::forward<Change>(change)();
    endFilterChange(QSortFilterProxyModel::Direction::Rows);
#else
    std::forward<Change>(change)();
    invalidateFilter();
#endif
}

void InputFilterModel::setGroup(const QString &group)
{
    if (m_group == group)
        return;
    applyFilterChange([&] { m_group = group; });
}

void InputFilterModel::setSearch(const QString &search)
{
    const QString trimmed = search.trimmed();
    if (m_search == trimmed)
        return;
    applyFilterChange([&] { m_search = trimmed; });
}

bool InputFilterModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    const QModelIndex index = sourceModel()->index(sourceRow, 0, sourceParent);
    return matchesGroup(index) && matchesSearch(index);
}

bool InputFilterModel::matchesGroup(const QModelIndex &index) const
{
    if (m_group.isEmpty())
        return true;
    // Aba inteligente: pelo tipo do input, não pelas abas gravadas nele.
    if (SmartTabs::isSmartKey(m_group))
        return SmartTabs::matches(m_group, InputKind::Value(index.data(InputModel::KindRole).toInt()));
    return index.data(InputModel::GroupsRole).toStringList().contains(m_group);
}

bool InputFilterModel::matchesSearch(const QModelIndex &index) const
{
    if (m_search.isEmpty())
        return true;
    const QString name = index.data(InputModel::NameRole).toString();
    const QString detail = index.data(InputModel::DetailRole).toString();
    return name.contains(m_search, Qt::CaseInsensitive) || detail.contains(m_search, Qt::CaseInsensitive);
}

} // namespace fourclip
