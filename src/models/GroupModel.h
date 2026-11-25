#pragma once

#include "Project.h"

#include <QAbstractListModel>
#include <QList>
#include <QPointer>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class InputModel;

// Abas de inputs com a contagem de inputs em cada uma. A aba "Todos" não está
// aqui: ela é a ausência de filtro e a interface a desenha à parte.
class GroupModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // [{id: chave, name: rótulo, color}] para listas de escolha no QML. Avisa a cada aba
    // criada, renomeada, recolorida, movida ou apagada (e ao abrir outro preset).
    Q_PROPERTY(QVariantList options READ options NOTIFY groupsChanged)

public:
    enum Role {
        KeyRole = Qt::UserRole + 1,
        LabelRole,
        ColorRole,
        CountRole,
    };

    explicit GroupModel(InputModel *inputs, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    void setGroups(QList<Group> groups);
    // Edições de uma aba só, com os sinais exatos (sem reset). Quem decide se pode é o
    // GroupsController.
    void append(const Group &group);
    bool update(const Group &group); // pela chave; false se não existe
    bool move(int from, int to);
    bool remove(const QString &key);
    int rowOf(const QString &key) const;
    const Group *find(const QString &key) const;
    QVariantList options() const;
    const QList<Group> &groups() const { return m_groups; }

signals:
    void groupsChanged();

private:
    void refreshCounts();

    QList<Group> m_groups;
    QPointer<InputModel> m_inputs;
};

} // namespace fourclip
