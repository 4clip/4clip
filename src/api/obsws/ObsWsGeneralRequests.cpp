#include "ObsWsGeneralRequests.h"

#include "PerformanceStats.h"

#include <QJsonArray>
#include <QSysInfo>

namespace fourclip {

ObsWsGeneralRequests::ObsWsGeneralRequests(const ObsWsRequests *table, PerformanceStats *stats)
    : m_table(table)
    , m_stats(stats)
{
}

void ObsWsGeneralRequests::registerIn(ObsWsRequests &table)
{
    table.add(QStringLiteral("GetVersion"), ApiPermission::Read,
              [this](const ObsWsRequestData &, const ObsWsCall &) { return version(); });
    table.add(QStringLiteral("GetStats"), ApiPermission::Read,
              [this](const ObsWsRequestData &, const ObsWsCall &call) { return stats(call); });
    table.add(QStringLiteral("GetStudioModeEnabled"), ApiPermission::Read, [](const ObsWsRequestData &, const ObsWsCall &) {
        return ObsWsResult::success({{QStringLiteral("studioModeEnabled"), true}});
    });
    table.add(QStringLiteral("Sleep"), ApiPermission::Read, [](const ObsWsRequestData &, const ObsWsCall &) {
        return ObsWsResult::failure(ObsWs::RequestStatus::UnsupportedRequestBatchExecutionType,
                                    tr("Sleep só vale dentro de um lote (RequestBatch) SerialRealtime."));
    });
}

ObsWsResult ObsWsGeneralRequests::version() const
{
    return ObsWsResult::success({
        {QStringLiteral("obsVersion"), QString(ObsWs::ObsCompatVersion)},
        {QStringLiteral("obsWebSocketVersion"), QString(ObsWs::ObsWebSocketVersion)},
        {QStringLiteral("rpcVersion"), ObsWs::RpcVersion},
        {QStringLiteral("availableRequests"), QJsonArray::fromStringList(m_table->names())},
        {QStringLiteral("supportedImageFormats"), QJsonArray()},
        {QStringLiteral("platform"), QSysInfo::productType()},
        {QStringLiteral("platformDescription"), QSysInfo::prettyProductName()},
        {QStringLiteral("fourclipVersion"), QCoreApplication::applicationVersion()},
    });
}

ObsWsResult ObsWsGeneralRequests::stats(const ObsWsCall &call) const
{
    QJsonObject data{
        {QStringLiteral("webSocketSessionIncomingMessages"), call.incomingMessages},
        {QStringLiteral("webSocketSessionOutgoingMessages"), call.outgoingMessages},
    };
    if (m_stats) {
        data.insert(QStringLiteral("cpuUsage"), m_stats->cpu());
        data.insert(QStringLiteral("activeFps"), m_stats->fps());
        data.insert(QStringLiteral("averageFrameRenderTime"), m_stats->renderMs());
    }
    return ObsWsResult::success(data);
}

} // namespace fourclip
