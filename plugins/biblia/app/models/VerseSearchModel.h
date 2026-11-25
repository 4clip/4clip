#pragma once

#include <QAbstractListModel>
#include <QList>
#include <QString>
#include <QtQml/qqmlregistration.h>

namespace fourclip::biblia {

// Resultados da busca por palavra (VerseFinder): referência, texto e onde está.
class VerseSearchModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo VerseFinder")
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Role {
        ReferenceRole = Qt::UserRole + 1, // "Salmos 23:1"
        TextRole,
        BookRole,    // "PSA"
        ChapterRole,
        NumberRole,  // primeiro número do registro
    };

    struct Row
    {
        QString reference;
        QString text;
        QString book;
        int chapter = 0;
        int number = 0;
        int end = 0;

        bool operator==(const Row &) const = default;
    };

    explicit VerseSearchModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    int count() const { return int(m_rows.size()); }
    // Linha inválida: Row vazia.
    Row at(int row) const { return m_rows.value(row); }

    // Busca nova: a lista é refeita (igual: nada muda).
    void setRows(const QList<Row> &rows);

signals:
    void countChanged();

private:
    QList<Row> m_rows;
};

} // namespace fourclip::biblia
