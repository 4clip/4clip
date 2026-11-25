#include "NdiSendWorker.h"

#include "NdiSender.h"

#include <algorithm>
#include <cstring>
#include <utility>

namespace fourclip {

namespace {

constexpr float NoAspectRatio = 0.0f; // o NDI usa xres/yres
constexpr int FloatBytes = int(sizeof(float));

} // namespace

NdiSendWorker::NdiSendWorker(std::unique_ptr<NdiSender> sender)
    : m_sender(std::move(sender))
    , m_frameTimes(std::size_t(VideoBuffers), 0)
    , m_blocks(std::size_t(AudioBlocks) * NdiAudioChannels * AudioBlockFrames, 0.0f)
    , m_blockFrames(std::size_t(AudioBlocks), 0)
    , m_blockTimes(std::size_t(AudioBlocks), 0)
{
}

NdiSendWorker::~NdiSendWorker()
{
    stop();
}

void NdiSendWorker::configureVideo(const NdiVideoFormat &format)
{
    std::unique_lock lock(m_mutex);
    m_idle.wait(lock, [this] { return !m_videoSlots.anyInUse(); });
    m_videoSlots.dropReady();
    m_video = format;
    m_frames.assign(std::size_t(VideoBuffers), std::vector<std::uint8_t>(format.valid() ? format.frameBytes() : 0));
}

void NdiSendWorker::configureAudio(int sampleRate)
{
    std::unique_lock lock(m_mutex);
    m_idle.wait(lock, [this] { return !m_audioSlots.anyInUse(); });
    m_audioSlots.dropReady();
    m_sampleRate = sampleRate;
}

void NdiSendWorker::start()
{
    if (running() || !m_sender)
        return;
    {
        const std::lock_guard lock(m_mutex);
        m_stopping = false;
    }
    m_thread = std::thread(&NdiSendWorker::run, this);
}

// O que estava na fila e não saiu é descartado; a fonte some da rede com o sender.
void NdiSendWorker::stop()
{
    {
        const std::lock_guard lock(m_mutex);
        m_stopping = true;
    }
    m_wake.notify_all();
    if (m_thread.joinable())
        m_thread.join();
    m_sender.reset();
}

bool NdiSendWorker::pushVideo(const NdiVideoPicture &picture)
{
    if (!fitsVideo(picture))
        return drop(m_droppedVideo);
    int slot = NdiBufferSlots::None;
    {
        const std::lock_guard lock(m_mutex);
        slot = m_videoSlots.reserve();
    }
    if (slot == NdiBufferSlots::None)
        return drop(m_droppedVideo);
    copyPicture(slot, picture);
    finishPush(m_videoSlots, slot);
    return true;
}

bool NdiSendWorker::pushAudio(const NdiAudioBlock &block)
{
    if (!block.planes[0] || block.frames <= 0 || block.frames > AudioBlockFrames || m_sampleRate <= 0)
        return drop(m_droppedAudio);
    int slot = NdiBufferSlots::None;
    {
        const std::lock_guard lock(m_mutex);
        slot = m_audioSlots.reserve();
    }
    if (slot == NdiBufferSlots::None)
        return drop(m_droppedAudio);
    copyBlock(slot, block);
    finishPush(m_audioSlots, slot);
    return true;
}

bool NdiSendWorker::fitsVideo(const NdiVideoPicture &picture) const
{
    return m_video.valid() && picture.data && picture.width == m_video.width && picture.height == m_video.height
           && picture.lineBytes >= m_video.lineBytes();
}

// Fora da trava: o buffer está "enchendo", ninguém mais mexe nele.
void NdiSendWorker::copyPicture(int slot, const NdiVideoPicture &picture)
{
    std::uint8_t *target = m_frames[std::size_t(slot)].data();
    const int line = m_video.lineBytes();
    for (int row = 0; row < m_video.height; ++row)
        std::memcpy(target + std::size_t(row) * std::size_t(line),
                    picture.data + std::size_t(row) * std::size_t(picture.lineBytes), std::size_t(line));
    m_frameTimes[std::size_t(slot)] = picture.timestampNs;
}

// Planar e compacto: o canal 1 começa logo depois das `frames` amostras do canal 0.
void NdiSendWorker::copyBlock(int slot, const NdiAudioBlock &block)
{
    float *target = blockData(slot);
    for (int channel = 0; channel < NdiAudioChannels; ++channel) {
        const float *plane = block.planes[channel] ? block.planes[channel] : block.planes[0];
        std::copy_n(plane, block.frames, target + std::size_t(channel) * std::size_t(block.frames));
    }
    m_blockFrames[std::size_t(slot)] = block.frames;
    m_blockTimes[std::size_t(slot)] = block.timestampNs;
}

float *NdiSendWorker::blockData(int slot)
{
    return m_blocks.data() + std::size_t(slot) * NdiAudioChannels * AudioBlockFrames;
}

void NdiSendWorker::finishPush(NdiBufferSlots &queue, int slot)
{
    {
        const std::lock_guard lock(m_mutex);
        queue.publish(slot);
    }
    m_wake.notify_one();
}

bool NdiSendWorker::drop(std::atomic<std::uint64_t> &counter)
{
    counter.fetch_add(1, std::memory_order_relaxed);
    return false;
}

void NdiSendWorker::run()
{
    std::unique_lock lock(m_mutex);
    while (true) {
        m_wake.wait(lock, [this] { return m_stopping || m_audioSlots.hasReady() || m_videoSlots.hasReady(); });
        if (m_stopping)
            return;
        sendNext(lock);
    }
}

// Um item por vez, áudio primeiro (blocos pequenos e frequentes). Chamado com a trava; solta-a
// durante a chamada ao NDI.
void NdiSendWorker::sendNext(std::unique_lock<std::mutex> &lock)
{
    const int block = m_audioSlots.takeOldest();
    const int frame = block == NdiBufferSlots::None ? m_videoSlots.takeOldest() : NdiBufferSlots::None;
    lock.unlock();
    if (block != NdiBufferSlots::None)
        sendAudio(block);
    else
        sendVideo(frame);
    lock.lock();
    if (block != NdiBufferSlots::None)
        m_audioSlots.release(block);
    else
        m_videoSlots.release(frame);
    m_idle.notify_all();
}

void NdiSendWorker::sendVideo(int slot)
{
    ndi::VideoFrameV2 frame{};
    frame.xres = m_video.width;
    frame.yres = m_video.height;
    frame.fourCc = m_video.fourCc;
    frame.frameRateN = m_video.frameRateN;
    frame.frameRateD = m_video.frameRateD;
    frame.pictureAspectRatio = NoAspectRatio;
    frame.frameFormat = ndi::FrameProgressive;
    frame.timecode = ndiTimecode(m_frameTimes[std::size_t(slot)]);
    frame.data = m_frames[std::size_t(slot)].data();
    frame.lineStrideBytes = m_video.lineBytes();
    m_sender->sendVideo(frame);
}

void NdiSendWorker::sendAudio(int slot)
{
    const int frames = m_blockFrames[std::size_t(slot)];
    ndi::AudioFrameV3 audio{};
    audio.sampleRate = m_sampleRate;
    audio.channels = NdiAudioChannels;
    audio.samples = frames;
    audio.timecode = ndiTimecode(m_blockTimes[std::size_t(slot)]);
    audio.fourCc = ndi::FourCcFltp;
    audio.data = reinterpret_cast<std::uint8_t *>(blockData(slot));
    audio.channelStrideBytes = frames * FloatBytes;
    m_sender->sendAudio(audio);
}

} // namespace fourclip
