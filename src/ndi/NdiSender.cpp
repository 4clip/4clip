#include "NdiSender.h"

#include <utility>

namespace fourclip {

std::unique_ptr<NdiSender> NdiSender::create(const ndi::NdiApi &api, const QString &name)
{
    std::unique_ptr<NdiSender> sender(new NdiSender(api, name.toUtf8()));
    const ndi::SendCreate settings{sender->m_name.constData(), nullptr, false, false};
    sender->m_instance = api.sendCreate(&settings);
    if (!sender->m_instance)
        return nullptr;
    return sender;
}

NdiSender::NdiSender(const ndi::NdiApi &api, QByteArray name)
    : m_api(api)
    , m_name(std::move(name))
{
}

NdiSender::~NdiSender()
{
    if (m_instance)
        m_api.sendDestroy(m_instance);
}

void NdiSender::sendVideo(const ndi::VideoFrameV2 &frame) const
{
    m_api.sendVideo(m_instance, &frame);
}

void NdiSender::sendAudio(const ndi::AudioFrameV3 &frame) const
{
    m_api.sendAudio(m_instance, &frame);
}

int NdiSender::receivers() const
{
    constexpr std::uint32_t NoWait = 0;
    return m_api.sendConnections(m_instance, NoWait);
}

QString NdiSender::networkName() const
{
    if (!m_api.sendSourceName)
        return {};
    const ndi::Source *source = m_api.sendSourceName(m_instance);
    return source && source->name ? QString::fromUtf8(source->name) : QString();
}

} // namespace fourclip
