#include "NdiSourceModel.h"

#include "NdiSourceName.h"

#include <QSet>

namespace fourclip {

NdiSourceModel::NdiSourceModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int NdiSourceModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_rows.size());
}

QVariant NdiSourceModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_rows.size())
        return {};
    const NdiSourceRow &row = m_rows.at(index.row());
    switch (role) {
    case NameRole: return row.info.name;
    case MachineRole: return NdiSourceName::machine(row.info.name);
    case SourceNameRole: return NdiSourceName::source(row.info.name);
    case AddressRole: return row.info.address;
    case OwnOutputRole: return row.ownOutput;
    default: return {};
    }
}

QHash<int, QByteArray> NdiSourceModel::roleNames() const
{
    return {
        {NameRole, "name"},
        {MachineRole, "machine"},
        {SourceNameRole, "sourceName"},
        {AddressRole, "address"},
        {OwnOutputRole, "ownOutput"},
    };
}

void NdiSourceModel::setRows(const QList<NdiSourceRow> &rows)
{
    const QList<NdiSourceRow> unique = withoutRepeats(rows);
    const int before = count();
    removeMissing(unique);
    updateKept(unique);
    appendNew(unique);
    if (count() != before)
        emit countChanged();
}

void NdiSourceModel::clear()
{
    if (m_rows.isEmpty())
        return;
    beginRemoveRows({}, 0, int(m_rows.size()) - 1);
    m_rows.clear();
    endRemoveRows();
    emit countChanged();
}

qsizetype NdiSourceModel::indexOf(const QString &name) const
{
    for (qsizetype i = 0; i < m_rows.size(); ++i) {
        if (m_rows.at(i).info.name == name)
            return i;
    }
    return -1;
}

// De trás para a frente: remover uma linha não muda o índice das que ainda faltam olhar.
void NdiSourceModel::removeMissing(const QList<NdiSourceRow> &rows)
{
    QSet<QString> names;
    for (const NdiSourceRow &row : rows)
        names.insert(row.info.name);
    for (qsizetype i = m_rows.size() - 1; i >= 0; --i) {
        if (names.contains(m_rows.at(i).info.name))
            continue;
        beginRemoveRows({}, int(i), int(i));
        m_rows.removeAt(i);
        endRemoveRows();
    }
}

void NdiSourceModel::updateKept(const QList<NdiSourceRow> &rows)
{
    for (const NdiSourceRow &row : rows) {
        const qsizetype i = indexOf(row.info.name);
        if (i < 0 || m_rows.at(i) == row)
            continue;
        QList<int> roles;
        if (m_rows.at(i).info.address != row.info.address)
            roles.append(AddressRole);
        if (m_rows.at(i).ownOutput != row.ownOutput)
            roles.append(OwnOutputRole);
        m_rows[i] = row;
        emit dataChanged(index(int(i)), index(int(i)), roles);
    }
}

void NdiSourceModel::appendNew(const QList<NdiSourceRow> &rows)
{
    for (const NdiSourceRow &row : rows) {
        if (indexOf(row.info.name) >= 0)
            continue;
        const int at = int(m_rows.size());
        beginInsertRows({}, at, at);
        m_rows.append(row);
        endInsertRows();
    }
}

QList<NdiSourceRow> NdiSourceModel::withoutRepeats(const QList<NdiSourceRow> &rows)
{
    QList<NdiSourceRow> unique;
    QSet<QString> seen;
    for (const NdiSourceRow &row : rows) {
        if (!seen.contains(row.info.name)) {
            seen.insert(row.info.name);
            unique.append(row);
        }
    }
    return unique;
}

} // namespace fourclip
