#pragma once

#include "Project.h"

#include <QAbstractListModel>
#include <QList>
#include <QPointer>
#include <QtQml/qqmlregistration.h>

namespace take {

class InputModel;

// Abas de inputs com a contagem de inputs em cada uma. A aba "Todos" não está
// aqui: ela é a ausência de filtro e a interface a desenha à parte.
class GroupModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

public:
    enum Role {
        KeyRole = Qt::UserRole + 1,
        LabelRole,
        ColorRole,
        CountRole,
    };
    Q_ENUM(Role)

    explicit GroupModel(InputModel *inputs, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setGroups(QList<Group> groups);
    // [{id: chave, name: rótulo}] para listas de escolha no QML.
    Q_INVOKABLE QVariantList options() const;
    const QList<Group> &groups() const { return m_groups; }

private:
    void refreshCounts();

    QList<Group> m_groups;
    QPointer<InputModel> m_inputs;
};

} // namespace take
