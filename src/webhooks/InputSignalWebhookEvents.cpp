#include "InputSignalWebhookEvents.h"

#include "InputModel.h"
#include "InputSignal.h"
#include "InputSignalWatch.h"
#include "StreamSource.h"
#include "StreamUrl.h"
#include "WebhookPayloads.h"

namespace fourclip {

namespace {

constexpr qint64 MsPerSecond = 1000;
const QString InputKey = QStringLiteral("input");

} // namespace

InputSignalWebhookEvents::InputSignalWebhookEvents(InputSignalWatch *watch, const InputModel *inputs, QObject *parent)
    : QObject(parent)
    , m_inputs(inputs)
{
    Q_ASSERT(watch && inputs);
    connect(watch, &InputSignalWatch::signalLost, this,
            [this](int inputId) { emit occurred(QStringLiteral("input.signal_lost"), lostData(inputId)); });
    connect(watch, &InputSignalWatch::signalRestored, this, [this](int inputId, qint64 downtimeMs) {
        emit occurred(QStringLiteral("input.signal_restored"),
                      {{InputKey, WebhookPayloads::input(*m_inputs, inputId)},
                       {QStringLiteral("downtime_s"), double(downtimeMs / MsPerSecond)}});
    });
    connect(watch, &InputSignalWatch::signalFailed, this, [this](int inputId, int signal) {
        emit occurred(QStringLiteral("input.signal_failed"), failedData(inputId, signal));
    });
}

QJsonObject InputSignalWebhookEvents::lostData(int inputId) const
{
    const Input *input = m_inputs->find(inputId);
    const StreamSource source = input ? StreamSource::fromSettings(input->settings) : StreamSource();
    return {{InputKey, WebhookPayloads::input(*m_inputs, inputId)},
            {QStringLiteral("protocol"), StreamUrl::protocolName(source.url).toLower()},
            {QStringLiteral("reconnecting"), source.reconnect}};
}

QJsonObject InputSignalWebhookEvents::failedData(int inputId, int signal) const
{
    const Input *input = m_inputs->find(inputId);
    const StreamSource source = input ? StreamSource::fromSettings(input->settings) : StreamSource();
    QJsonObject data{{InputKey, WebhookPayloads::input(*m_inputs, inputId)},
                     {QStringLiteral("reason"), InputSignal::reason(InputSignal::Value(signal))},
                     {QStringLiteral("port"), StreamUrl::listenerPort(source)}};
    if (const QString address = StreamUrl::listenerHost(source); !address.isEmpty())
        data.insert(QStringLiteral("address"), address);
    return data;
}

} // namespace fourclip
