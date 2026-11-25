#include "ExternalPluginModel.h"

#include <array>

namespace fourclip {

namespace {

struct RoleKey
{
    int role;
    const char *name; // no QML
    const char *key;  // na linha de ExternalPluginsController::plugins()
};

constexpr std::array<RoleKey, 16> Roles{{
    {ExternalPluginModel::PluginIdRole, "pluginId", "id"},
    {ExternalPluginModel::NameRole, "name", "name"},
    {ExternalPluginModel::VersionRole, "version", "version"},
    {ExternalPluginModel::VendorRole, "vendor", "vendor"},
    {ExternalPluginModel::DescriptionRole, "pluginDescription", "description"},
    {ExternalPluginModel::PermissionsRole, "permissions", "permissions"},
    {ExternalPluginModel::SignedRole, "signed", "signed"},
    {ExternalPluginModel::KeyIdRole, "keyId", "keyId"},
    {ExternalPluginModel::ProblemRole, "problem", "problem"},
    {ExternalPluginModel::ActiveRole, "active", "active"},
    {ExternalPluginModel::ProcessStateRole, "processState", "state"},
    {ExternalPluginModel::RestartsRole, "restarts", "restarts"},
    {ExternalPluginModel::FailureReasonRole, "failureReason", "failureReason"},
    {ExternalPluginModel::VersionsRole, "versions", "versions"},
    {ExternalPluginModel::PreviousVersionRole, "previousVersion", "previousVersion"},
    {ExternalPluginModel::PendingVersionRole, "pendingVersion", "pendingVersion"},
}};

const RoleKey *find(int role)
{
    for (const RoleKey &entry : Roles) {
        if (entry.role == role)
            return &entry;
    }
    return nullptr;
}

} // namespace

ExternalPluginModel::ExternalPluginModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int ExternalPluginModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant ExternalPluginModel::data(const QModelIndex &index, int role) const
{
    const RoleKey *entry = find(role);
    if (!entry || !checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid))
        return {};
    return m_rows.at(index.row()).value(QString::fromLatin1(entry->key));
}

QHash<int, QByteArray> ExternalPluginModel::roleNames() const
{
    QHash<int, QByteArray> names;
    for (const RoleKey &entry : Roles)
        names.insert(entry.role, entry.name);
    return names;
}

// Instalar e desinstalar inserem e tiram linhas; o resto só muda papéis. Se a ordem mudou (raro:
// releitura do disco ao trocar o idioma), recomeça a lista.
void ExternalPluginModel::sync(const QVariantList &rows)
{
    QStringList ids;
    for (const QVariant &row : rows)
        ids.append(idOf(row.toMap()));
    const int before = count();
    removeMissing(ids);
    if (keepsOrder(ids))
        mergeInOrder(rows);
    else
        replaceAll(rows);
    if (count() != before)
        emit countChanged();
}

// Mesma ordem: quem já está aqui só muda papéis; os novos entram no lugar deles.
void ExternalPluginModel::mergeInOrder(const QVariantList &rows)
{
    for (int row = 0; row < rows.size(); ++row) {
        const QVariantMap next = rows.at(row).toMap();
        if (row < count() && idOf(m_rows.at(row)) == idOf(next)) {
            update(row, next);
            continue;
        }
        beginInsertRows({}, row, row);
        m_rows.insert(row, next);
        endInsertRows();
    }
}

void ExternalPluginModel::replaceAll(const QVariantList &rows)
{
    beginResetModel();
    m_rows.clear();
    for (const QVariant &row : rows)
        m_rows.append(row.toMap());
    endResetModel();
}

QString ExternalPluginModel::idOf(const QVariantMap &row)
{
    return row.value(QStringLiteral("id")).toString();
}

void ExternalPluginModel::removeMissing(const QStringList &ids)
{
    for (int row = count() - 1; row >= 0; --row) {
        if (ids.contains(idOf(m_rows.at(row))))
            continue;
        beginRemoveRows({}, row, row);
        m_rows.removeAt(row);
        endRemoveRows();
    }
}

// Os que já estão aqui aparecem em `ids` na mesma ordem (os novos entram entre eles).
bool ExternalPluginModel::keepsOrder(const QStringList &ids) const
{
    qsizetype next = 0;
    for (const QVariantMap &row : m_rows) {
        next = ids.indexOf(idOf(row), next);
        if (next < 0)
            return false;
        ++next;
    }
    return true;
}

void ExternalPluginModel::update(int row, const QVariantMap &next)
{
    QList<int> changed;
    for (const RoleKey &entry : Roles) {
        const QString key = QString::fromLatin1(entry.key);
        if (m_rows.at(row).value(key) != next.value(key))
            changed.append(entry.role);
    }
    if (changed.isEmpty())
        return;
    m_rows[row] = next;
    emit dataChanged(index(row), index(row), changed);
}

} // namespace fourclip
