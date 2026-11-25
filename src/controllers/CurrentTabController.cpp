#include "CurrentTabController.h"

#include "GroupsController.h"
#include "SmartTabModel.h"
#include "SmartTabs.h"

namespace fourclip {

CurrentTabController::CurrentTabController(const GroupsController *groups, const SmartTabModel *smartTabs,
                                           QObject *parent)
    : QObject(parent)
    , m_smartTabs(smartTabs)
{
    Q_ASSERT(groups && smartTabs);
    connect(groups, &GroupsController::removed, this, &CurrentTabController::onGroupRemoved);
    connect(smartTabs, &SmartTabModel::tabsChanged, this, &CurrentTabController::onSmartTabsChanged);
}

QString CurrentTabController::userGroupKey() const
{
    return SmartTabs::isSmartKey(m_key) ? QString() : m_key;
}

void CurrentTabController::setKey(const QString &key)
{
    if (m_key == key)
        return;
    m_key = key;
    emit changed();
}

void CurrentTabController::onGroupRemoved(const QString &key)
{
    if (m_key == key)
        setKey({});
}

void CurrentTabController::onSmartTabsChanged()
{
    if (SmartTabs::isSmartKey(m_key) && m_smartTabs && !m_smartTabs->contains(m_key))
        setKey({});
}

} // namespace fourclip
