#include "ObsWsOutputRequests.h"

#include "ApiFunctions.h"
#include "OutputController.h"

namespace fourclip {

namespace {

constexpr int MillisecondsPerSecond = 1000;
const QString OutputActiveKey = QStringLiteral("outputActive");

} // namespace

ObsWsOutputRequests::ObsWsOutputRequests(ApiFunctions *functions, OutputController *output)
    : m_functions(functions)
    , m_output(output)
    , m_stream{QStringLiteral("StartStreaming"), QStringLiteral("StopStreaming"), &OutputController::streaming,
               &OutputController::streamingSeconds}
    , m_record{QStringLiteral("StartRecording"), QStringLiteral("StopRecording"), &OutputController::recording,
               &OutputController::recordingSeconds}
{
}

void ObsWsOutputRequests::registerIn(ObsWsRequests &table)
{
    addOutput(table, QStringLiteral("Stream"), m_stream);
    addOutput(table, QStringLiteral("Record"), m_record);
}

void ObsWsOutputRequests::addOutput(ObsWsRequests &table, const QString &suffix, const Output &output)
{
    const Output *each = &output; // um membro: vive tanto quanto este objeto
    table.add(QStringLiteral("Get%1Status").arg(suffix), ApiPermission::Read,
              [this, each](const ObsWsRequestData &, const ObsWsCall &) { return status(*each); });
    table.add(QStringLiteral("Start%1").arg(suffix), ApiPermission::Broadcast,
              [this, each](const ObsWsRequestData &, const ObsWsCall &call) { return start(*each, call); });
    table.add(QStringLiteral("Stop%1").arg(suffix), ApiPermission::Broadcast,
              [this, each](const ObsWsRequestData &, const ObsWsCall &call) { return stop(*each, call); });
    table.add(QStringLiteral("Toggle%1").arg(suffix), ApiPermission::Broadcast,
              [this, each](const ObsWsRequestData &, const ObsWsCall &call) { return toggle(*each, call); });
}

ObsWsResult ObsWsOutputRequests::start(const Output &output, const ObsWsCall &call)
{
    if (isActive(output))
        return ObsWsResult::failure(ObsWs::RequestStatus::OutputRunning, tr("A saída já está ligada."));
    return ObsWsRequests::fromApi(m_functions->execute(output.startFunction, {}, call.granted));
}

ObsWsResult ObsWsOutputRequests::stop(const Output &output, const ObsWsCall &call)
{
    if (!isActive(output))
        return ObsWsResult::failure(ObsWs::RequestStatus::OutputNotRunning, tr("A saída não está ligada."));
    ObsWsResult result = ObsWsRequests::fromApi(m_functions->execute(output.stopFunction, {}, call.granted));
    if (result.ok() && &output == &m_record)
        result.data = recordingPath();
    return result;
}

// {outputActive}: o estado pedido (o OBS responde antes de a saída confirmar).
ObsWsResult ObsWsOutputRequests::toggle(const Output &output, const ObsWsCall &call)
{
    const bool wasActive = isActive(output);
    ObsWsResult result = wasActive ? stop(output, call) : start(output, call);
    if (result.ok())
        result.data.insert(OutputActiveKey, !wasActive);
    return result;
}

ObsWsResult ObsWsOutputRequests::status(const Output &output) const
{
    const int seconds = (m_output->*output.seconds)();
    QJsonObject data{
        {OutputActiveKey, isActive(output)},
        {QStringLiteral("outputTimecode"), OutputController::formatElapsed(seconds) + QStringLiteral(".000")},
        {QStringLiteral("outputDuration"), qint64(seconds) * MillisecondsPerSecond},
    };
    if (&output == &m_record)
        data.insert(QStringLiteral("outputPaused"), false); // o 4clip não pausa gravação
    return ObsWsResult::success(data);
}

bool ObsWsOutputRequests::isActive(const Output &output) const
{
    return (m_output->*output.active)();
}

QJsonObject ObsWsOutputRequests::recordingPath() const
{
    const QString path = m_output->recordingFile();
    return path.isEmpty() ? QJsonObject() : QJsonObject{{QStringLiteral("outputPath"), path}};
}

} // namespace fourclip
