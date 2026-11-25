#pragma once

#include <QAbstractListModel>
#include <QList>
#include <QString>
#include <QtQml/qqmlregistration.h>

namespace fourclip::biblia {

// Versões da Bíblia do servidor e as baixadas (VersionsPanel): nome, sigla, revisão, "parcial",
// estado do download, tamanho em disco e o erro do último download.
class VersionListModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo plugin Bíblia")
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Role {
        VersionIdRole = Qt::UserRole + 1,
        NameRole,
        AbbreviationRole,
        RevisionRole,
        PartialRole,
        StateRole,    // "available", "downloading", "installed", "update", "failed"
        SizeTextRole, // "4,2 MB" (só das baixadas)
        ErrorRole,    // texto do último erro (vazio sem erro)
    };

    struct Row
    {
        QString versionId;
        QString name;
        QString abbreviation;
        QString revision;
        bool partial = false;
        QString state;
        QString sizeText;
        QString error;

        bool operator==(const Row &) const = default;
    };

    explicit VersionListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    int count() const { return int(m_rows.size()); }
    const QList<Row> &rows() const { return m_rows; }

    // Mesmas versões na mesma ordem: dataChanged só nos papéis que mudaram; senão, refeita.
    void setRows(const QList<Row> &rows);

signals:
    void countChanged();

private:
    static QList<int> changedRoles(const Row &before, const Row &after);

    QList<Row> m_rows;
};

} // namespace fourclip::biblia
