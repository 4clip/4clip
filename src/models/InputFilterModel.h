#pragma once

#include <QSortFilterProxyModel>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

// Inputs visíveis na grade: filtra pela aba atual (do operador ou inteligente, ver SmartTabs) e
// pelo texto da busca (nome ou detalhe).
class InputFilterModel : public QSortFilterProxyModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

public:
    explicit InputFilterModel(QObject *parent = nullptr);

    // Chave da aba; vazio mostra todos.
    void setGroup(const QString &group);
    void setSearch(const QString &search);

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    bool matchesGroup(const QModelIndex &index) const;
    bool matchesSearch(const QModelIndex &index) const;

    template<typename Change>
    void applyFilterChange(Change &&change);

    QString m_group;
    QString m_search;
};

} // namespace fourclip
