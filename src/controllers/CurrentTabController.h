#pragma once

#include <QObject>
#include <QPointer>
#include <QString>

namespace fourclip {

class GroupsController;
class SmartTabModel;

// A aba aberta na grade de inputs (App.currentGroup): vazia é "Todos", a chave de uma aba do
// operador ou de uma aba inteligente (SmartTabs). Regra: se a aba aberta deixa de existir (o
// operador apagou a aba, desligou as abas inteligentes ou apagou o último input do tipo), a
// grade volta para "Todos", e nunca fica vazia sem aba marcada.
class CurrentTabController : public QObject
{
    Q_OBJECT

public:
    CurrentTabController(const GroupsController *groups, const SmartTabModel *smartTabs, QObject *parent = nullptr);

    QString key() const { return m_key; }
    // A aba do operador aberta; vazia em "Todos" e nas abas inteligentes.
    QString userGroupKey() const;
    void setKey(const QString &key);

signals:
    void changed();

private:
    void onGroupRemoved(const QString &key);
    void onSmartTabsChanged();

    QPointer<const SmartTabModel> m_smartTabs;
    QString m_key;
};

} // namespace fourclip
