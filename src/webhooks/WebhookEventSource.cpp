#include "WebhookEventSource.h"

#include "SwitcherWebhookEvents.h"

#include <utility>

namespace take {

WebhookEventSource::WebhookEventSource(Parts parts, QObject *parent)
    : QObject(parent)
    , m_switcher(new SwitcherWebhookEvents(parts.state, parts.inputs, parts.switcher, this))
    , m_output(new OutputWebhookEvents(std::move(parts.output), this))
    , m_system(new SystemWebhookEvents(std::move(parts.system), this))
{
    connect(m_switcher, &SwitcherWebhookEvents::occurred, this, &WebhookEventSource::occurred);
    connect(m_output, &OutputWebhookEvents::occurred, this, &WebhookEventSource::occurred);
    connect(m_system, &SystemWebhookEvents::occurred, this, &WebhookEventSource::occurred);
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

} // namespace take
