#include "MultiviewModel.h"

#include <algorithm>

namespace fourclip {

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
    if (role == LevelLeftRole)
        return m_levels.at(index.row()).left;
    if (role == LevelRightRole)
        return m_levels.at(index.row()).right;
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
    case MeterRole: return cell.meter;
    case MutedRole: return cell.muted;
    default: return {};
    }
}

QHash<int, QByteArray> MultiviewModel::roleNames() const
{
    return {
        {NumberRole, "number"},       {SourceKeyRole, "sourceKey"},     {SourceKindRole, "sourceKind"},
        {InputIdRole, "inputId"},     {InputNumberRole, "inputNumber"}, {NameRole, "name"},
        {TallyRole, "tally"},         {ColumnRole, "column"},           {RowRole, "row"},
        {ColumnSpanRole, "columnSpan"}, {RowSpanRole, "rowSpan"},     {MeterRole, "meter"},
        {MutedRole, "muted"},         {LevelLeftRole, "levelLeft"},   {LevelRightRole, "levelRight"},
    };
}

// Todos os papéis de roleNames menos os níveis (que vêm de setLevels, não das células): um papel
// novo entra sozinho na comparação de setCells, em qualquer lugar do enum.
QList<int> MultiviewModel::cellRoles() const
{
    QList<int> roles = roleNames().keys();
    roles.removeAll(LevelLeftRole);
    roles.removeAll(LevelRightRole);
    std::sort(roles.begin(), roles.end());
    return roles;
}

void MultiviewModel::setCells(const QList<MultiviewCell> &cells)
{
    if (cells.size() != m_cells.size()) {
        beginResetModel();
        m_cells = cells;
        m_levels = QList<Level>(cells.size());
        endResetModel();
        return;
    }
    const QList<int> roles = cellRoles();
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

void MultiviewModel::setLevels(int row, double leftDb, double rightDb)
{
    if (row < 0 || row >= m_levels.size())
        return;
    const Level level{leftDb, rightDb};
    if (m_levels.at(row) == level)
        return;
    m_levels[row] = level;
    emit dataChanged(index(row), index(row), {LevelLeftRole, LevelRightRole});
}

} // namespace fourclip
