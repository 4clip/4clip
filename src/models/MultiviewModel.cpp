#include "MultiviewModel.h"

namespace take {

namespace {

QString tallyKey(MultiviewCell::Tally tally)
{
    switch (tally) {
    case MultiviewCell::Tally::Program: return QStringLiteral("program");
    case MultiviewCell::Tally::Preview: return QStringLiteral("preview");
    default: return {};
    }
}

} // namespace

MultiviewModel::MultiviewModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int MultiviewModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_cells.size());
}

QVariant MultiviewModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_cells.size())
        return {};
    return value(m_cells.at(index.row()), index.row(), role);
}

QVariant MultiviewModel::value(const MultiviewCell &cell, int index, int role)
{
    switch (role) {
    case NumberRole: return index + 1;
    case SourceKeyRole: return cell.source.key();
    case SourceKindRole: return cell.source.key().section(QLatin1Char(':'), 0, 0);
    case InputIdRole: return cell.source.input;
    case InputNumberRole: return cell.inputNumber;
    case NameRole: return cell.name;
    case TallyRole: return tallyKey(cell.tally);
    case ColumnRole: return cell.rect.column;
    case RowRole: return cell.rect.row;
    case ColumnSpanRole: return cell.rect.columnSpan;
    case RowSpanRole: return cell.rect.rowSpan;
    default: return {};
    }
}

QHash<int, QByteArray> MultiviewModel::roleNames() const
{
    return {
        {NumberRole, "number"},       {SourceKeyRole, "sourceKey"},     {SourceKindRole, "sourceKind"},
        {InputIdRole, "inputId"},     {InputNumberRole, "inputNumber"}, {NameRole, "name"},
        {TallyRole, "tally"},         {ColumnRole, "column"},           {RowRole, "row"},
        {ColumnSpanRole, "columnSpan"}, {RowSpanRole, "rowSpan"},
    };
}

void MultiviewModel::setCells(const QList<MultiviewCell> &cells)
{
    if (cells.size() != m_cells.size()) {
        beginResetModel();
        m_cells = cells;
        endResetModel();
        return;
    }
    const QList<int> roles = roleNames().keys();
    for (int i = 0; i < cells.size(); ++i) {
        QList<int> changed;
        for (int role : roles) {
            if (value(m_cells.at(i), i, role) != value(cells.at(i), i, role))
                changed.append(role);
        }
        m_cells[i] = cells.at(i);
        if (!changed.isEmpty())
            emit dataChanged(index(i), index(i), changed);
    }
}

} // namespace take
