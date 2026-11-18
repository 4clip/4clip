#pragma once

#include "Multiview.h"

#include <QAbstractListModel>
#include <QList>
#include <QtQml/qqmlregistration.h>

namespace take {

// Um quadro do multiview, já resolvido pelo MultiviewController.
struct MultiviewCell
{
    enum class Tally { None, Program, Preview };

    OutputSource source;      // None também quando o input do quadro foi apagado
    MultiviewCellRect rect;
    int inputNumber = 0;      // número do input na grade (0 se não é input)
    QString name;             // nome do input
    Tally tally = Tally::None;

    bool operator==(const MultiviewCell &) const = default;
};

// Quadros do multiview, para a prévia nas Configurações e para a janela do multiview.
class MultiviewModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

public:
    enum Role {
        NumberRole = Qt::UserRole + 1, // 1 em diante
        SourceKeyRole,
        SourceKindRole, // "program" | "preview" | "input" | "none"
        InputIdRole,
        InputNumberRole,
        NameRole,
        TallyRole, // "program" | "preview" | ""
        ColumnRole,
        RowRole,
        ColumnSpanRole,
        RowSpanRole,
    };
    Q_ENUM(Role)

    explicit MultiviewModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Mesmo número de quadros: avisa só os papéis que mudaram. Outro layout: lista nova.
    void setCells(const QList<MultiviewCell> &cells);
    const QList<MultiviewCell> &cells() const { return m_cells; }

private:
    static QVariant value(const MultiviewCell &cell, int index, int role);

    QList<MultiviewCell> m_cells;
};

} // namespace take
