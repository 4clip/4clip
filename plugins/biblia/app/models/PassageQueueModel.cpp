#include "PassageQueueModel.h"

#include "BibleReading.h"
#include "PassageText.h"
#include "ReferenceFormat.h"

#include <QCoreApplication>

namespace fourclip::biblia {

namespace {

// Contexto explícito (QT_TRANSLATE_NOOP): o lupdate grava o mesmo que o translate procura.
QString translated(const char *text)
{
    return QCoreApplication::translate("Biblia", text);
}

// "BT · 6 versículos"; sem a versão em memória, só a sigla.
QString detailOf(const Passage &passage, const PassageText &text)
{
    const QString abbreviation = text.abbreviation(passage.version);
    const int count = text.verseCount(passage);
    if (count <= 0)
        return abbreviation;
    if (count == 1)
        return translated(QT_TRANSLATE_NOOP("Biblia", "%1 · 1 versículo")).arg(abbreviation);
    return translated(QT_TRANSLATE_NOOP("Biblia", "%1 · %2 versículos")).arg(abbreviation, QString::number(count));
}

// Os papéis que mudaram de `before` para `after`.
QList<int> changedRoles(const PassageQueueModel::Row &before, const PassageQueueModel::Row &after)
{
    QList<int> roles;
    if (before.reference != after.reference)
        roles.append(PassageQueueModel::ReferenceRole);
    if (before.compact != after.compact)
        roles.append(PassageQueueModel::CompactRole);
    if (before.detail != after.detail)
        roles.append(PassageQueueModel::DetailRole);
    if (before.current != after.current)
        roles.append(PassageQueueModel::CurrentRole);
    if (before.available != after.available)
        roles.append(PassageQueueModel::AvailableRole);
    return roles;
}

} // namespace

PassageQueueModel::PassageQueueModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int PassageQueueModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_rows.size());
}

QVariant PassageQueueModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_rows.size())
        return {};
    const Row &row = m_rows.at(index.row());
    switch (role) {
    case ReferenceRole: return row.reference;
    case CompactRole: return row.compact;
    case DetailRole: return row.detail;
    case CurrentRole: return row.current;
    case AvailableRole: return row.available;
    default: return {};
    }
}

QHash<int, QByteArray> PassageQueueModel::roleNames() const
{
    return {{ReferenceRole, "reference"},
            {CompactRole, "compact"},
            {DetailRole, "detail"},
            {CurrentRole, "current"},
            {AvailableRole, "available"}};
}

void PassageQueueModel::setRows(const QList<Row> &rows)
{
    if (rows.size() != m_rows.size()) {
        beginResetModel();
        m_rows = rows;
        endResetModel();
        emit countChanged();
        return;
    }
    for (int row = 0; row < rows.size(); ++row) {
        const QList<int> roles = changedRoles(m_rows.at(row), rows.at(row));
        if (roles.isEmpty())
            continue;
        m_rows[row] = rows.at(row);
        emit dataChanged(index(row), index(row), roles);
    }
}

QList<PassageQueueModel::Row> PassageQueueModel::rowsOf(const BibleReading &reading, const PassageText &text)
{
    QList<Row> rows;
    for (const Passage &passage : reading.queue().items()) {
        rows.append({ReferenceFormat::withVersion(text.reference(passage), text.abbreviation(passage.version)),
                     text.compact(passage), detailOf(passage, text), passage == reading.passage(),
                     text.isInstalled(passage.version)});
    }
    return rows;
}

} // namespace fourclip::biblia
