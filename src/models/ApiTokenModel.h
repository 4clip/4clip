#pragma once

#include "ApiClientToken.h"

#include <QAbstractListModel>
#include <QList>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

// Tokens extras da API na tabela "Permissões por token" (o principal tem a linha própria).
class ApiTokenModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Role {
        TokenIdRole = Qt::UserRole + 1, // para App.api.tokens.rename/setPermission/revoke
        NameRole,
        MaskedRole,      // "stk_aP3x••••••••"
        PermissionsRole, // QStringList de chaves ("read", "inputs"...)
        CreatedAtRole,
        LastUsedAtRole, // QDateTime; inválido se nunca usado
    };

    struct Row
    {
        ApiClientToken token;
        QString masked;
    };

    explicit ApiTokenModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return int(m_rows.size()); }

    void append(const Row &row);
    // Avisa só os papéis que mudaram.
    void update(const ApiClientToken &token);
    void remove(const QString &tokenId);

signals:
    void countChanged();

private:
    int rowOf(const QString &tokenId) const;

    QList<Row> m_rows;
};

} // namespace fourclip
