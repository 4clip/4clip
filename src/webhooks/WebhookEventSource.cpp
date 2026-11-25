#include "WebhookEventSource.h"

#include "CloudWebhookEvents.h"
#include "InputSignalWebhookEvents.h"
#include "SwitcherWebhookEvents.h"

#include <utility>

namespace fourclip {

WebhookEventSource::WebhookEventSource(Parts parts, QObject *parent)
    : QObject(parent)
    , m_switcher(new SwitcherWebhookEvents(parts.state, parts.inputs, parts.switcher, this))
    , m_output(new OutputWebhookEvents(std::move(parts.output), this))
    , m_system(new SystemWebhookEvents(std::move(parts.system), this))
{
    connect(m_switcher, &SwitcherWebhookEvents::occurred, this, &WebhookEventSource::occurred);
    connect(m_output, &OutputWebhookEvents::occurred, this, &WebhookEventSource::occurred);
    connect(m_system, &SystemWebhookEvents::occurred, this, &WebhookEventSource::occurred);
    if (parts.cloud) {
        m_cloud = new CloudWebhookEvents(parts.cloud, this);
        connect(m_cloud, &CloudWebhookEvents::occurred, this, &WebhookEventSource::occurred);
    }
    if (parts.signalWatch) {
        auto *inputSignals = new InputSignalWebhookEvents(parts.signalWatch, parts.inputs, this);
        connect(inputSignals, &InputSignalWebhookEvents::occurred, this, &WebhookEventSource::occurred);
    }
}

void WebhookEventSource::beginProjectChange()
{
    m_switcher->pause();
}

void WebhookEventSource::endProjectChange()
{
    m_switcher->resume();
}

void WebhookEventSource::announceStartup()
{
    m_system->announceStartup();
}

} // namespace fourclip
