#include "ExternalOutputModel.h"

namespace fourclip {

namespace {

using Status = ExternalOutputRow::Status;

struct NamedStatus
{
    Status status;
    QLatin1String key;
};

constexpr NamedStatus StatusKeys[] = {
    {Status::Off, QLatin1String("off")},
    {Status::Fullscreen, QLatin1String("fullscreen")},
    {Status::Windowed, QLatin1String("window")},
    {Status::NoSecondScreen, QLatin1String("noSecondScreen")},
    {Status::Starting, QLatin1String("starting")},
    {Status::Live, QLatin1String("live")},
    {Status::Failed, QLatin1String("failed")},
    {Status::Disconnected, QLatin1String("disconnected")},
    {Status::ScreenInUse, QLatin1String("inUse")},
    {Status::Unavailable, QLatin1String("unavailable")},
};

// "input:7" -> "input"; "screen:DELL" -> "screen".
QString kindOf(const QString &key)
{
    return key.section(QLatin1Char(':'), 0, 0);
}

} // namespace

ExternalOutputModel::ExternalOutputModel(QObject *parent)
    : QAbstractListModel(parent)
{
}

int ExternalOutputModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_rows.size());
}

QVariant ExternalOutputModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_rows.size())
        return {};
    return value(m_rows.at(index.row()), index.row(), role);
}

QVariant ExternalOutputModel::value(const ExternalOutputRow &row, int index, int role)
{
    switch (role) {
    case NumberRole: return index + 1;
    case SourceKeyRole: return row.output.source.key();
    case SourceKindRole: return kindOf(row.output.source.key());
    case InputIdRole: return row.output.source.input;
    case DestinationKeyRole: return row.output.destination.key();
    case DestinationKindRole: return kindOf(row.output.destination.key());
    case ActiveRole: return row.output.active;
    case StatusRole: return statusKey(row.status);
    case ShowsWindowRole: return row.showsWindow();
    case FullscreenRole: return row.status == Status::Fullscreen;
    case ScreenIndexRole: return row.screenIndex;
    case ScreenNameRole: return row.screen.name;
    case ScreenWidthRole: return row.screen.width;
    case ScreenHeightRole: return row.screen.height;
    case RefreshRateRole: return row.screen.refreshHz;
    case ConflictWithRole: return row.conflictWith;
    case NetworkNameRole: return row.networkName;
    case ReasonKeyRole: return row.reasonKey;
    default: return {};
    }
}

QHash<int, QByteArray> ExternalOutputModel::roleNames() const
{
    return {
        {NumberRole, "number"},
        {SourceKeyRole, "sourceKey"},
        {SourceKindRole, "sourceKind"},
        {InputIdRole, "inputId"},
        {DestinationKeyRole, "destinationKey"},
        {DestinationKindRole, "destinationKind"},
        {ActiveRole, "active"},
        {StatusRole, "status"},
        {ShowsWindowRole, "showsWindow"},
        {FullscreenRole, "fullscreen"},
        {ScreenIndexRole, "screenIndex"},
        {ScreenNameRole, "screenName"},
        {ScreenWidthRole, "screenWidth"},
        {ScreenHeightRole, "screenHeight"},
        {RefreshRateRole, "refreshRate"},
        {ConflictWithRole, "conflictWith"},
        {NetworkNameRole, "networkName"},
        {ReasonKeyRole, "reasonKey"},
    };
}

void ExternalOutputModel::setRows(const QList<ExternalOutputRow> &rows)
{
    if (rows.size() != m_rows.size()) {
        beginResetModel();
        m_rows = rows;
        endResetModel();
        return;
    }
    const QList<int> roles = roleNames().keys();
    for (int i = 0; i < rows.size(); ++i) {
        QList<int> changed;
        for (int role : roles) {
            if (value(m_rows.at(i), i, role) != value(rows.at(i), i, role))
                changed.append(role);
        }
        m_rows[i] = rows.at(i);
        if (!changed.isEmpty())
            emit dataChanged(index(i), index(i), changed);
    }
}

QString ExternalOutputModel::statusKey(ExternalOutputRow::Status status)
{
    for (const NamedStatus &named : StatusKeys) {
        if (named.status == status)
            return named.key;
    }
    return QStringLiteral("off");
}

} // namespace fourclip
