#include "SmartTabModel.h"

#include "InputModel.h"

namespace fourclip {

SmartTabModel::SmartTabModel(InputModel *inputs, QObject *parent)
    : QAbstractListModel(parent)
    , m_inputs(inputs)
{
    Q_ASSERT(inputs);
    connect(inputs, &QAbstractItemModel::modelReset, this, &SmartTabModel::sync);
    connect(inputs, &QAbstractItemModel::rowsInserted, this, &SmartTabModel::sync);
    connect(inputs, &QAbstractItemModel::rowsRemoved, this, &SmartTabModel::sync);
    connect(inputs, &QAbstractItemModel::dataChanged, this,
            [this](const QModelIndex &, const QModelIndex &, const QList<int> &roles) {
                if (roles.isEmpty() || roles.contains(InputModel::KindRole))
                    sync();
            });
}

int SmartTabModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_tabs.size());
}

QVariant SmartTabModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid))
        return {};
    const SmartTabs::Category category = m_tabs.at(index.row());
    switch (role) {
    case KeyRole: return SmartTabs::keyOf(category);
    case LabelRole: return SmartTabs::label(category);
    case ColorRole: return SmartTabs::color(category);
    case CountRole: return m_inputs ? SmartTabs::countIn(category, m_inputs->inputs()) : 0;
    default: return {};
    }
}

QHash<int, QByteArray> SmartTabModel::roleNames() const
{
    return {
        {KeyRole, "key"},
        {LabelRole, "label"},
        {ColorRole, "dotColor"},
        {CountRole, "count"},
    };
}

void SmartTabModel::setEnabled(bool enabled)
{
    if (m_enabled == enabled)
        return;
    m_enabled = enabled;
    emit enabledChanged();
    sync();
}

bool SmartTabModel::contains(const QString &key) const
{
    for (SmartTabs::Category category : m_tabs) {
        if (SmartTabs::keyOf(category) == key)
            return true;
    }
    return false;
}

void SmartTabModel::retranslate()
{
    if (!m_tabs.isEmpty())
        emit dataChanged(index(0), index(int(m_tabs.size()) - 1), {LabelRole});
}

void SmartTabModel::sync()
{
    const QList<SmartTabs::Category> wanted =
        m_enabled && m_inputs ? SmartTabs::visible(m_inputs->inputs()) : QList<SmartTabs::Category>{};
    const QList<SmartTabs::Category> before = m_tabs;
    removeUnwanted(wanted);
    insertMissing(wanted);
    if (!m_tabs.isEmpty())
        emit dataChanged(index(0), index(int(m_tabs.size()) - 1), {CountRole});
    if (m_tabs != before)
        emit tabsChanged();
}

void SmartTabModel::removeUnwanted(const QList<SmartTabs::Category> &wanted)
{
    for (int row = int(m_tabs.size()) - 1; row >= 0; --row) {
        if (wanted.contains(m_tabs.at(row)))
            continue;
        beginRemoveRows({}, row, row);
        m_tabs.removeAt(row);
        endRemoveRows();
    }
}

// As duas listas seguem a ordem das categorias: o que falta entra na posição de `wanted`.
void SmartTabModel::insertMissing(const QList<SmartTabs::Category> &wanted)
{
    for (int row = 0; row < wanted.size(); ++row) {
        if (row < m_tabs.size() && m_tabs.at(row) == wanted.at(row))
            continue;
        beginInsertRows({}, row, row);
        m_tabs.insert(row, wanted.at(row));
        endInsertRows();
    }
}

} // namespace fourclip
