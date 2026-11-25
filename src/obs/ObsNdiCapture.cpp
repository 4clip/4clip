#include "ObsNdiCapture.h"

#include "Logging.h"

#include <util/platform.h>

#include <algorithm>
#include <optional>

namespace fourclip {

namespace {

// A partir daqui o vídeo é HD: matriz 709 (abaixo, 601), como as câmeras.
constexpr std::uint32_t HdHeight = 720;
constexpr int StereoChannels = 2;
constexpr std::uint64_t NsPerMs = 1000000;

ndi::RecvBandwidth bandwidthOf(NdiSource::Bandwidth bandwidth)
{
    return bandwidth == NdiSource::Bandwidth::Low ? ndi::BandwidthLowest : ndi::BandwidthHighest;
}

std::optional<video_format> formatOf(ndi::VideoFourCc fourCc)
{
    switch (fourCc) {
    case ndi::FourCcUyvy: return VIDEO_FORMAT_UYVY;
    case ndi::FourCcBgra: return VIDEO_FORMAT_BGRA;
    case ndi::FourCcBgrx: return VIDEO_FORMAT_BGRX;
    }
    return std::nullopt; // outro formato (a recepção pede UYVY/BGRA): descartado
}

bool usable(const ndi::VideoFrameV2 &frame)
{
    return frame.data && frame.xres > 0 && frame.yres > 0 && frame.lineStrideBytes > 0;
}

bool usable(const ndi::AudioFrameV3 &frame)
{
    return frame.data && frame.fourCc == ndi::FourCcFltp && frame.samples > 0 && frame.channels > 0
           && frame.sampleRate > 0 && frame.channelStrideBytes > 0;
}

// YUV em faixa limitada: a libobs precisa da matriz de conversão para RGB.
void describeYuv(obs_source_frame2 &frame)
{
    const video_colorspace space = frame.height >= HdHeight ? VIDEO_CS_709 : VIDEO_CS_601;
    frame.range = VIDEO_RANGE_PARTIAL;
    video_format_get_parameters_for_format(space, frame.range, frame.format, frame.color_matrix,
                                           frame.color_range_min, frame.color_range_max);
}

} // namespace

ObsNdiCapture::ObsNdiCapture(obs_source_t *source, const ndi::NdiApi &api, const NdiSource &settings)
    : m_source(source)
    , m_receiveAudio(settings.receiveAudio)
    , m_sendsTally(settings.tally)
    , m_receiver(NdiReceiver::create(api, settings.ndiName, bandwidthOf(settings.bandwidth)))
{
    if (!m_receiver) {
        qCWarning(lcEngine) << "NDI: não deu para receber" << settings.ndiName;
        return; // a fonte fica preta e o sinal em "conectando"
    }
    m_thread = std::thread([this] { run(); });
}

ObsNdiCapture::~ObsNdiCapture()
{
    m_stopping.store(true, std::memory_order_relaxed);
    if (m_thread.joinable())
        m_thread.join();
    m_receiver.reset();
}

void ObsNdiCapture::setTally(const ndi::Tally &tally)
{
    if (!m_sendsTally)
        return;
    const int bits = (tally.onProgram ? TallyProgram : 0) | (tally.onPreview ? TallyPreview : 0);
    m_wantedTally.store(bits, std::memory_order_relaxed);
}

void ObsNdiCapture::run()
{
    while (!m_stopping.load(std::memory_order_relaxed)) {
        applyTally();
        m_receiver->capture(CaptureTimeoutMs, *this);
        clearIfStale();
    }
}

// Uma vez só por queda: sem isso a libobs continuaria desenhando o último quadro recebido.
void ObsNdiCapture::clearIfStale()
{
    if (m_lastVideoNs == 0 || os_gettime_ns() - m_lastVideoNs < StaleVideoMs * NsPerMs)
        return;
    m_lastVideoNs = 0;
    obs_source_output_video2(m_source, nullptr);
}

void ObsNdiCapture::applyTally()
{
    const int wanted = m_wantedTally.load(std::memory_order_relaxed);
    if (wanted == m_sentTally)
        return;
    m_sentTally = wanted;
    m_receiver->setTally({(wanted & TallyProgram) != 0, (wanted & TallyPreview) != 0});
}

void ObsNdiCapture::receiveVideo(const ndi::VideoFrameV2 &video)
{
    const std::optional<video_format> format = formatOf(video.fourCc);
    if (!format || !usable(video))
        return;
    obs_source_frame2 frame{};
    frame.data[0] = video.data;
    frame.linesize[0] = std::uint32_t(video.lineStrideBytes);
    frame.width = std::uint32_t(video.xres);
    frame.height = std::uint32_t(video.yres);
    frame.timestamp = os_gettime_ns();
    m_lastVideoNs = frame.timestamp;
    frame.format = *format;
    if (*format == VIDEO_FORMAT_UYVY)
        describeYuv(frame);
    else
        frame.range = VIDEO_RANGE_FULL;
    obs_source_output_video2(m_source, &frame);
}

void ObsNdiCapture::receiveAudio(const ndi::AudioFrameV3 &audio)
{
    if (!m_receiveAudio || !usable(audio))
        return;
    const int channels = std::min(audio.channels, StereoChannels);
    obs_source_audio block{};
    for (int channel = 0; channel < channels; ++channel)
        block.data[channel] = audio.data + std::size_t(channel) * std::size_t(audio.channelStrideBytes);
    block.frames = std::uint32_t(audio.samples);
    block.speakers = channels == 1 ? SPEAKERS_MONO : SPEAKERS_STEREO;
    block.format = AUDIO_FORMAT_FLOAT_PLANAR;
    block.samples_per_sec = std::uint32_t(audio.sampleRate);
    block.timestamp = os_gettime_ns();
    obs_source_output_audio(m_source, &block);
}

} // namespace fourclip
