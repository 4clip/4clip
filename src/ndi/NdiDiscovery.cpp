#include "NdiDiscovery.h"

#include "Logging.h"
#include "NdiFinder.h"

#include <utility>

namespace fourclip {

NdiDiscovery::NdiDiscovery(const ndi::NdiApi &api, Changed changed)
    : m_api(api)
    , m_changed(std::move(changed))
{
    m_timer.setInterval(PollMs);
    QObject::connect(&m_timer, &QTimer::timeout, &m_timer, [this] { poll(); });
}

NdiDiscovery::~NdiDiscovery() = default;

void NdiDiscovery::start()
{
    if (m_finder)
        return;
    m_finder = NdiFinder::create(m_api);
    if (!m_finder) {
        qCWarning(lcEngine) << "NDI: a busca de fontes não começou";
        return;
    }
    m_last.clear();
    m_announced = false;
    m_timer.start();
    QTimer::singleShot(0, &m_timer, [this] { poll(); });
}

void NdiDiscovery::stop()
{
    m_timer.stop();
    m_finder.reset();
}

void NdiDiscovery::poll()
{
    if (!m_finder)
        return;
    NdiSourceList sources = m_finder->sources();
    if (m_announced && sources == m_last)
        return;
    m_last = std::move(sources);
    m_announced = true;
    m_changed(m_last);
}

} // namespace fourclip
