#pragma once

#include "BibleTypes.h"

#include <QAbstractListModel>
#include <QList>
#include <QtQml/qqmlregistration.h>

namespace fourclip::biblia {

// Livros da versão escolhida no seletor (BiblePicker), na ordem do pacote.
class BookListModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo BiblePicker")
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Role {
        CodeRole = Qt::UserRole + 1, // "PSA"
        NameRole,                    // "Salmos"
        AbbreviationRole,            // "Sl"
        ChapterCountRole,
    };

    explicit BookListModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    int count() const { return int(m_books.size()); }
    // Linha do livro; -1 se não está na lista.
    int rowOf(const QString &code) const;

    // Lista igual: nada muda.
    void setBooks(const QList<Book> &books);

signals:
    void countChanged();

private:
    QList<Book> m_books;
};

} // namespace fourclip::biblia
