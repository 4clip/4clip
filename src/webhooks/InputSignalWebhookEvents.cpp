#include "InputSignalWebhookEvents.h"

#include "InputModel.h"
#include "InputSignalWatch.h"
#include "StreamSource.h"
#include "StreamUrl.h"
#include "WebhookPayloads.h"

namespace take {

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
}

QJsonObject InputSignalWebhookEvents::lostData(int inputId) const
{
    const Input *input = m_inputs->find(inputId);
    const StreamSource source = input ? StreamSource::fromSettings(input->settings) : StreamSource();
    return {{InputKey, WebhookPayloads::input(*m_inputs, inputId)},
            {QStringLiteral("protocol"), StreamUrl::protocolName(source.url).toLower()},
            {QStringLiteral("reconnecting"), source.reconnect}};
}

} // namespace take
