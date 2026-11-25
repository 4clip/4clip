#include "ObsWsBatch.h"

#include "ObsWsMessages.h"

#include <QDeadlineTimer>
#include <QTimer>

#include <algorithm>

namespace fourclip {

namespace {

const QString RequestIdKey = QStringLiteral("requestId");
const QString RequestTypeKey = QStringLiteral("requestType");
const QString RequestsKey = QStringLiteral("requests");
const QString HaltKey = QStringLiteral("haltOnFailure");
const QString ExecutionKey = QStringLiteral("executionType");
const QString SleepType = QStringLiteral("Sleep");
const QString SleepKey = QStringLiteral("sleepMillis");

bool isRunnable(int execution)
{
    return execution == int(ObsWs::BatchExecution::SerialRealtime) || execution == int(ObsWs::BatchExecution::SerialFrame)
        || execution == int(ObsWs::BatchExecution::Parallel);
}

} // namespace

std::optional<ObsWsBatch::Invalid> ObsWsBatch::validate(const QJsonObject &data)
{
    using ObsWs::CloseCode;
    if (!data.contains(RequestIdKey) || !data.contains(RequestsKey))
        return Invalid{CloseCode::MissingDataField, tr("O lote precisa de requestId e requests.")};
    if (!data.value(RequestsKey).isArray() || (data.contains(HaltKey) && !data.value(HaltKey).isBool())
        || (data.contains(ExecutionKey) && !data.value(ExecutionKey).isDouble()))
        return Invalid{CloseCode::InvalidDataFieldType, tr("Tipo errado em requests, haltOnFailure ou executionType.")};
    const int execution = data.value(ExecutionKey).toInt(int(ObsWs::BatchExecution::SerialRealtime));
    if (!isRunnable(execution))
        return Invalid{CloseCode::InvalidDataFieldValue, tr("executionType inválido: %1").arg(execution)};
    if (data.value(RequestsKey).toArray().size() > MaxRequests)
        return Invalid{CloseCode::InvalidDataFieldValue, tr("Pedidos demais num lote (máximo %1).").arg(MaxRequests)};
    return std::nullopt;
}

ObsWsBatch::ObsWsBatch(Parts parts, const QJsonObject &data, QObject *parent)
    : QObject(parent)
    , m_parts(std::move(parts))
    , m_requestId(data.value(RequestIdKey))
    , m_haltOnFailure(data.value(HaltKey).toBool())
    , m_execution(ObsWs::BatchExecution(data.value(ExecutionKey).toInt(int(ObsWs::BatchExecution::SerialRealtime))))
    , m_requests(data.value(RequestsKey).toArray())
{
}

void ObsWsBatch::start()
{
    runNext();
}

void ObsWsBatch::runNext()
{
    while (m_next < m_requests.size() && !m_halted) {
        const std::optional<ObsWsCall> call = m_parts.call();
        if (!call) {
            deleteLater(); // a conexão saiu: não responde nada
            return;
        }
        const QJsonObject request = m_requests.at(m_next++).toObject();
        const std::optional<ObsWsResult> result = run(request, *call);
        if (!result)
            return; // Sleep: continua quando o tempo passar
        record(request, *result);
    }
    finish();
}

std::optional<ObsWsResult> ObsWsBatch::run(const QJsonObject &request, const ObsWsCall &call)
{
    const QJsonValue type = request.value(RequestTypeKey);
    if (!type.isString() || type.toString().isEmpty())
        return ObsWsResult::failure(ObsWs::RequestStatus::MissingRequestType, tr("Falta o requestType."));
    if (m_execution == ObsWs::BatchExecution::SerialFrame)
        return ObsWsResult::failure(ObsWs::RequestStatus::UnsupportedRequestBatchExecutionType,
                                    tr("O 4clip não executa lotes SerialFrame."));
    if (type.toString() == SleepType && m_execution == ObsWs::BatchExecution::SerialRealtime)
        return sleep(request, call);
    return m_parts.requests->run(type.toString(), request.value(QStringLiteral("requestData")), call);
}

// nullopt se o Sleep foi agendado: o resultado entra quando ele acabar.
std::optional<ObsWsResult> ObsWsBatch::sleep(const QJsonObject &request, const ObsWsCall &call)
{
    if (!call.granted.testFlag(ApiPermission::Read))
        return ObsWsRequests::forbidden(ApiPermission::Read);
    const ObsWsRequestData data(request.value(QStringLiteral("requestData")));
    if (auto invalid = data.checkNumber(SleepKey, 0, MaxSleepMs))
        return invalid;
    const int millis = int(data.value(SleepKey).toDouble());
    wakeUpAfter(millis, request, QDeadlineTimer(millis, Qt::PreciseTimer));
    return std::nullopt;
}

void ObsWsBatch::wakeUpAfter(int millis, const QJsonObject &request, const QDeadlineTimer &deadline)
{
    QTimer::singleShot(millis, Qt::PreciseTimer, this, [this, request, deadline] { wakeUp(request, deadline); });
}

// O Sleep do OBS dura pelo menos sleepMillis. O timer do Windows anda no tique do sistema
// (~15,6 ms) e pode disparar antes do prazo medido pelo relógio monotônico: então espera o resto.
void ObsWsBatch::wakeUp(const QJsonObject &request, const QDeadlineTimer &deadline)
{
    if (!deadline.hasExpired()) {
        wakeUpAfter(std::max(1, int(deadline.remainingTime())), request, deadline);
        return;
    }
    record(request, ObsWsResult::success());
    runNext();
}

void ObsWsBatch::record(const QJsonObject &request, const ObsWsResult &result)
{
    m_results.append(ObsWsMessages::requestResult(request.value(RequestTypeKey).toString(),
                                                  request.value(RequestIdKey), result));
    m_halted = m_haltOnFailure && !result.ok();
}

void ObsWsBatch::finish()
{
    emit finished(ObsWsMessages::batchResponse(m_requestId, m_results));
    deleteLater();
}

} // namespace fourclip
