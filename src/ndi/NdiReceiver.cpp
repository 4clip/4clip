#include "NdiReceiver.h"

#include <utility>

namespace fourclip {

namespace {

// Como o 4clip aparece para quem envia (lista de receptores do NDI Studio Monitor, por exemplo).
constexpr const char *ReceiverName = "4clip";

} // namespace

std::unique_ptr<NdiReceiver> NdiReceiver::create(const ndi::NdiApi &api, const QString &source,
                                                 ndi::RecvBandwidth bandwidth)
{
    std::unique_ptr<NdiReceiver> receiver(new NdiReceiver(api, source.toUtf8()));
    constexpr bool AllowVideoFields = false;
    const ndi::RecvCreateV3 settings{{receiver->m_source.constData(), nullptr},
                                     ndi::ColorUyvyBgra,
                                     bandwidth,
                                     AllowVideoFields,
                                     receiver->m_name.constData()};
    receiver->m_instance = api.recvCreate(&settings);
    if (!receiver->m_instance)
        return nullptr;
    return receiver;
}

NdiReceiver::NdiReceiver(const ndi::NdiApi &api, QByteArray source)
    : m_api(api)
    , m_source(std::move(source))
    , m_name(ReceiverName)
{
}

NdiReceiver::~NdiReceiver()
{
    if (m_instance)
        m_api.recvDestroy(m_instance);
}

ndi::FrameType NdiReceiver::capture(std::uint32_t timeoutMs, NdiFrameSink &sink)
{
    ndi::VideoFrameV2 video{};
    ndi::AudioFrameV3 audio{};
    ndi::MetadataFrame metadata{};
    const ndi::FrameType type = m_api.recvCapture(m_instance, &video, &audio, &metadata, timeoutMs);
    switch (type) {
    case ndi::FrameVideo:
        sink.receiveVideo(video);
        m_api.recvFreeVideo(m_instance, &video);
        break;
    case ndi::FrameAudio:
        sink.receiveAudio(audio);
        m_api.recvFreeAudio(m_instance, &audio);
        break;
    case ndi::FrameMetadata:
        m_api.recvFreeMetadata(m_instance, &metadata);
        break;
    default: break; // nada chegou, erro ou aviso de estado: nada a liberar
    }
    return type;
}

void NdiReceiver::setTally(const ndi::Tally &tally)
{
    static_cast<void>(m_api.recvSetTally(m_instance, &tally));
}

} // namespace fourclip
