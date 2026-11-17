#pragma once

#include "Input.h"

#include <QAbstractListModel>
#include <QList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

namespace take {

// Lista de inputs do projeto, na ordem da grade.
class InputModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Role {
        InputIdRole = Qt::UserRole + 1,
        NumberRole,
        NameRole,
        KindRole,
        DetailRole,
        SlideTitleRole,
        SlideTextRole,
        GroupsRole,
        MutedRole,
        SettingsRole,
    };

    explicit InputModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return int(m_inputs.size()); }
    void setInputs(QList<Input> inputs);
    void append(const Input &input);
    bool replace(const Input &input); // mesmo id; false se não existe
    bool remove(InputId id);
    InputId nextId() const;
    int countOfKind(InputKind::Value kind) const;
    const QList<Input> &inputs() const { return m_inputs; }
    const Input *find(InputId id) const;
    int rowOf(InputId id) const;
    bool contains(InputId id) const { return rowOf(id) >= 0; }
    int countInGroup(const QString &groupKey) const;

    // Dados de um input para o QML (vazio se o id não existe).
    Q_INVOKABLE QVariantMap get(int inputId) const;
    // "4 · Hinário", usado nos cabeçalhos dos monitores; vazio se o id não existe.
    Q_INVOKABLE QString label(int inputId) const;
    Q_INVOKABLE void toggleMute(int inputId);

signals:
    void countChanged();

private:
    QList<Input> m_inputs;
};

} // namespace take
