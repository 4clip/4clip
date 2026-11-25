#pragma once

#include <QAbstractListModel>
#include <QList>
#include <QString>
#include <QtQml/qqmlregistration.h>

namespace fourclip::biblia {

class BibleReading;
class PassageText;

// "LEITURAS DE HOJE": a fila da leitura do preset, para a janela Bíblia, a aba e o formulário.
class PassageQueueModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo plugin Bíblia")
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Role {
        ReferenceRole = Qt::UserRole + 1, // "Salmos 23:1–6 · BT"
        CompactRole,                      // "Sl 23:1–6"
        DetailRole,                       // "BT · 6 versículos"
        CurrentRole,                      // a passagem que está sendo lida
        AvailableRole,                    // a versão está baixada neste computador
    };

    struct Row
    {
        QString reference;
        QString compact;
        QString detail;
        bool current = false;
        bool available = false;

        bool operator==(const Row &) const = default;
    };

    explicit PassageQueueModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    int count() const { return int(m_rows.size()); }

    // Mesmo tamanho: dataChanged só nas linhas que mudaram; outro tamanho: a lista é refeita.
    void setRows(const QList<Row> &rows);
    // As linhas da fila de `reading` com os textos de `text`.
    static QList<Row> rowsOf(const BibleReading &reading, const PassageText &text);

signals:
    void countChanged();

private:
    QList<Row> m_rows;
};

} // namespace fourclip::biblia
