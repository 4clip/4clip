// Runtime do NDI de mentira para os testes: exporta as mesmas funções NDIlib_* que o 4clip
// resolve (NdiLibrary), com as declarações do NdiAbi.h, e guarda o que foi chamado num estado
// global. O teste inspeciona e configura pelas funções fourclip_fake_ndi_* (FakeNdiControl.h). Nunca
// fica num caminho que o app procura. Sem Qt: é uma biblioteca C++ simples.
//
// Com FOURCLIP_FAKE_NDI_WITHOUT_AUDIO_V3, falta NDIlib_send_send_audio_v3: um runtime "antigo", que
// o 4clip precisa recusar como incompleto.
//
// fourclip_fake_ndi_hold_video(true) faz o envio de vídeo esperar até ser solto: é como o teste
// "para" a thread de envio do NdiSendWorker para encher a fila.
//
// Input: a busca (find) devolve as fontes de fourclip_fake_ndi_set_sources; um receiver de uma fonte
// que está nessa lista recebe, alternando, quadros sintéticos de vídeo (UYVY 64x36 cinza) e de
// som (1024 amostras estéreo em float planar, um seno), um a cada FakeFramePacingMs; fonte fora da
// lista não manda nada (o capture espera o tempo pedido e volta sem quadro). Cada quadro entregue
// precisa voltar pelo free_* (vazamento = teste falha), e o tally fica guardado.

#include "FakeNdiRecords.h"
#include "NdiAbi.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#if defined(_WIN32)
#define FOURCLIP_FAKE_NDI_EXPORT extern "C" __declspec(dllexport)
#else
#define FOURCLIP_FAKE_NDI_EXPORT extern "C" __attribute__((visibility("default")))
#endif

using namespace fourclip::ndi;
using fourclip::test::FakeNdiAudio;
using fourclip::test::FakeNdiReceive;
using fourclip::test::FakeNdiVideo;

struct fourclip::ndi::SendInstanceTag
{
    std::string name;
    Source source;
};

struct fourclip::ndi::FindInstanceTag
{
    std::vector<std::pair<std::string, std::string>> found; // nome, endereço (cópia da última leitura)
    std::vector<Source> sources;                             // aponta para `found`
};

struct fourclip::ndi::RecvInstanceTag
{
    std::string source;
    int delivered = 0; // quadros entregues por este receiver (alterna vídeo e som)
};

namespace {

struct FakeState
{
    std::mutex mutex;
    bool cpuSupported = true;
    int initializeCalls = 0;
    int destroyCalls = 0;
    int sendersCreated = 0;
    int sendersDestroyed = 0;
    int videoFrames = 0;
    int audioFrames = 0;
    std::string lastSenderName;
    FakeNdiVideo lastVideo;
    FakeNdiAudio lastAudio;
    bool holdVideo = false;
    int heldVideo = 0; // envios de vídeo esperando agora
    std::condition_variable released;
    std::vector<std::pair<std::string, std::string>> sources; // na "rede": nome, endereço
    int findersCreated = 0;
    int findersDestroyed = 0;
    std::string lastReceiverSource;
    FakeNdiReceive receive;
};

FakeState &state()
{
    static FakeState instance;
    return instance;
}

int valueOf(int FakeState::*counter)
{
    std::lock_guard lock(state().mutex);
    return state().*counter;
}

void bump(int FakeState::*counter)
{
    std::lock_guard lock(state().mutex);
    ++(state().*counter);
}

} // namespace

FOURCLIP_FAKE_NDI_EXPORT bool NDIlib_initialize()
{
    bump(&FakeState::initializeCalls);
    return true;
}

FOURCLIP_FAKE_NDI_EXPORT void NDIlib_destroy()
{
    bump(&FakeState::destroyCalls);
}

FOURCLIP_FAKE_NDI_EXPORT const char *NDIlib_version()
{
    return "Fake NDI 6.0 (testes do 4clip)";
}

FOURCLIP_FAKE_NDI_EXPORT bool NDIlib_is_supported_CPU()
{
    std::lock_guard lock(state().mutex);
    return state().cpuSupported;
}

FOURCLIP_FAKE_NDI_EXPORT SendInstance NDIlib_send_create(const SendCreate *create)
{
    auto *sender = new SendInstanceTag{create && create->name ? create->name : "", {}};
    sender->source = {sender->name.c_str(), nullptr};
    std::lock_guard lock(state().mutex);
    ++state().sendersCreated;
    state().lastSenderName = sender->name;
    return sender;
}

FOURCLIP_FAKE_NDI_EXPORT void NDIlib_send_destroy(SendInstance sender)
{
    bump(&FakeState::sendersDestroyed);
    delete sender;
}

namespace {

constexpr int BgraBytesPerPixel = 4;
constexpr int AlphaByte = 3;
constexpr int SampledLineStep = 8; // uma linha em cada 8: o bastante e barato a 30 quadros/s

// Cor e alfa de um quadro BGRA/BGRX (ver FakeNdiVideo).
void measureBgra(const VideoFrameV2 &frame, FakeNdiVideo &video)
{
    video.maxColor = 0;
    video.minAlpha = 255;
    video.maxAlpha = 0;
    for (int y = 0; y < frame.yres; y += SampledLineStep) {
        const std::uint8_t *line = frame.data + std::size_t(y) * std::size_t(frame.lineStrideBytes);
        for (int x = 0; x < frame.xres; ++x) {
            const std::uint8_t *pixel = line + std::size_t(x) * BgraBytesPerPixel;
            video.maxColor = std::max({video.maxColor, int(pixel[0]), int(pixel[1]), int(pixel[2])});
            video.minAlpha = std::min(video.minAlpha, int(pixel[AlphaByte]));
            video.maxAlpha = std::max(video.maxAlpha, int(pixel[AlphaByte]));
        }
    }
}

FakeNdiVideo recordOf(const VideoFrameV2 &frame, int count)
{
    FakeNdiVideo video;
    video.frames = count;
    video.xres = frame.xres;
    video.yres = frame.yres;
    video.fourCc = frame.fourCc;
    video.lineStrideBytes = frame.lineStrideBytes;
    video.timecode = frame.timecode;
    if (frame.data && frame.yres > 0 && frame.lineStrideBytes > 0) {
        video.firstByte = frame.data[0];
        video.lastByte = frame.data[std::size_t(frame.yres) * std::size_t(frame.lineStrideBytes) - 1];
        if (frame.fourCc == FourCcBgra || frame.fourCc == FourCcBgrx)
            measureBgra(frame, video);
    }
    return video;
}

[[maybe_unused]] float peakOf(const AudioFrameV3 &frame)
{
    float peak = 0.0f;
    for (int index = 0; index < frame.samples; ++index) {
        float sample = 0.0f;
        std::memcpy(&sample, frame.data + std::size_t(index) * sizeof(float), sizeof(float));
        peak = std::max(peak, std::fabs(sample));
    }
    return peak;
}

[[maybe_unused]] FakeNdiAudio recordOf(const AudioFrameV3 &frame, int count)
{
    FakeNdiAudio audio;
    audio.blocks = count;
    audio.sampleRate = frame.sampleRate;
    audio.channels = frame.channels;
    audio.samples = frame.samples;
    audio.fourCc = frame.fourCc;
    audio.channelStrideBytes = frame.channelStrideBytes;
    audio.timecode = frame.timecode;
    if (frame.data && frame.samples > 0) {
        std::memcpy(&audio.firstLeft, frame.data, sizeof(float));
        audio.peak = peakOf(frame);
        if (frame.channels > 1)
            std::memcpy(&audio.firstRight, frame.data + frame.channelStrideBytes, sizeof(float));
    }
    return audio;
}

} // namespace

FOURCLIP_FAKE_NDI_EXPORT void NDIlib_send_send_video_v2(SendInstance, const VideoFrameV2 *frame)
{
    std::unique_lock lock(state().mutex);
    FakeState &fake = state();
    ++fake.heldVideo;
    fake.released.wait(lock, [&fake] { return !fake.holdVideo; });
    --fake.heldVideo;
    ++fake.videoFrames;
    if (frame)
        fake.lastVideo = recordOf(*frame, fake.videoFrames);
}

#ifndef FOURCLIP_FAKE_NDI_WITHOUT_AUDIO_V3
FOURCLIP_FAKE_NDI_EXPORT void NDIlib_send_send_audio_v3(SendInstance, const AudioFrameV3 *frame)
{
    std::lock_guard lock(state().mutex);
    ++state().audioFrames;
    if (frame)
        state().lastAudio = recordOf(*frame, state().audioFrames);
}
#endif

FOURCLIP_FAKE_NDI_EXPORT int NDIlib_send_get_no_connections(SendInstance, std::uint32_t)
{
    return 0;
}

FOURCLIP_FAKE_NDI_EXPORT const Source *NDIlib_send_get_source_name(SendInstance sender)
{
    return sender ? &sender->source : nullptr;
}

// Busca de fontes.

FOURCLIP_FAKE_NDI_EXPORT FindInstance NDIlib_find_create_v2(const FindCreate *)
{
    bump(&FakeState::findersCreated);
    return new FindInstanceTag;
}

FOURCLIP_FAKE_NDI_EXPORT void NDIlib_find_destroy(FindInstance finder)
{
    bump(&FakeState::findersDestroyed);
    delete finder;
}

// A lista vale até a próxima leitura ou o find_destroy, como no NDI.
FOURCLIP_FAKE_NDI_EXPORT const Source *NDIlib_find_get_current_sources(FindInstance finder, std::uint32_t *count)
{
    {
        std::lock_guard lock(state().mutex);
        finder->found = state().sources;
    }
    finder->sources.clear();
    for (const auto &[name, address] : finder->found)
        finder->sources.push_back({name.c_str(), address.empty() ? nullptr : address.c_str()});
    if (count)
        *count = std::uint32_t(finder->sources.size());
    return finder->sources.empty() ? nullptr : finder->sources.data();
}

// Recepção.

namespace {

constexpr int FakeFramePacingMs = 20;
constexpr int FakeVideoWidth = 64;
constexpr int FakeVideoHeight = 36;
constexpr int FakeUyvyBytesPerPixel = 2;
constexpr std::uint8_t FakeGray = 0x80; // UYVY: U, Y e V no meio = cinza
constexpr int FakeSampleRate = 48000;
constexpr int FakeChannels = 2;
constexpr int FakeSamples = 1024;
constexpr float FakeToneHz = 440.0f;
constexpr float FakeToneLevel = 0.25f;
constexpr float TwoPi = 6.28318530718f;

bool onTheNetwork(const std::string &name)
{
    std::lock_guard lock(state().mutex);
    const auto &sources = state().sources;
    return std::any_of(sources.cbegin(), sources.cend(), [&name](const auto &each) { return each.first == name; });
}

void fillVideo(VideoFrameV2 *frame)
{
    const int stride = FakeVideoWidth * FakeUyvyBytesPerPixel;
    const std::size_t bytes = std::size_t(stride) * FakeVideoHeight;
    *frame = {};
    frame->xres = FakeVideoWidth;
    frame->yres = FakeVideoHeight;
    frame->fourCc = FourCcUyvy;
    frame->frameRateN = 30000;
    frame->frameRateD = 1001;
    frame->frameFormat = FrameProgressive;
    frame->data = new std::uint8_t[bytes];
    std::memset(frame->data, FakeGray, bytes);
    frame->lineStrideBytes = stride;
}

void fillAudio(AudioFrameV3 *frame)
{
    *frame = {};
    frame->sampleRate = FakeSampleRate;
    frame->channels = FakeChannels;
    frame->samples = FakeSamples;
    frame->fourCc = FourCcFltp;
    frame->channelStrideBytes = int(FakeSamples * sizeof(float));
    auto *samples = new float[std::size_t(FakeChannels) * FakeSamples];
    for (int index = 0; index < FakeSamples; ++index) {
        const float value = FakeToneLevel * std::sin(TwoPi * FakeToneHz * float(index) / float(FakeSampleRate));
        samples[index] = value;
        samples[FakeSamples + index] = value;
    }
    frame->data = reinterpret_cast<std::uint8_t *>(samples);
}

} // namespace

FOURCLIP_FAKE_NDI_EXPORT RecvInstance NDIlib_recv_create_v3(const RecvCreateV3 *create)
{
    auto *receiver = new RecvInstanceTag;
    receiver->source = create && create->source.name ? create->source.name : "";
    std::lock_guard lock(state().mutex);
    FakeNdiReceive &receive = state().receive;
    ++receive.receiversCreated;
    receive.bandwidth = create ? create->bandwidth : -1;
    receive.color = create ? create->color : -1;
    receive.allowVideoFields = create && create->allowVideoFields;
    state().lastReceiverSource = receiver->source;
    return receiver;
}

FOURCLIP_FAKE_NDI_EXPORT void NDIlib_recv_destroy(RecvInstance receiver)
{
    {
        std::lock_guard lock(state().mutex);
        ++state().receive.receiversDestroyed;
    }
    delete receiver;
}

FOURCLIP_FAKE_NDI_EXPORT FrameType NDIlib_recv_capture_v3(RecvInstance receiver, VideoFrameV2 *video, AudioFrameV3 *audio,
                                                      MetadataFrame *, std::uint32_t timeoutMs)
{
    if (!receiver || !onTheNetwork(receiver->source)) {
        std::this_thread::sleep_for(std::chrono::milliseconds(timeoutMs));
        return FrameNone;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(std::min<std::uint32_t>(timeoutMs, FakeFramePacingMs)));
    const bool sendVideo = receiver->delivered++ % 2 == 0;
    std::lock_guard lock(state().mutex);
    if (sendVideo && video) {
        fillVideo(video);
        ++state().receive.videoCaptured;
        return FrameVideo;
    }
    if (!sendVideo && audio) {
        fillAudio(audio);
        ++state().receive.audioCaptured;
        return FrameAudio;
    }
    return FrameNone;
}

FOURCLIP_FAKE_NDI_EXPORT void NDIlib_recv_free_video_v2(RecvInstance, const VideoFrameV2 *frame)
{
    if (frame)
        delete[] frame->data;
    std::lock_guard lock(state().mutex);
    ++state().receive.videoFreed;
}

FOURCLIP_FAKE_NDI_EXPORT void NDIlib_recv_free_audio_v3(RecvInstance, const AudioFrameV3 *frame)
{
    if (frame)
        delete[] reinterpret_cast<float *>(frame->data);
    std::lock_guard lock(state().mutex);
    ++state().receive.audioFreed;
}

FOURCLIP_FAKE_NDI_EXPORT void NDIlib_recv_free_metadata(RecvInstance, const MetadataFrame *)
{
    std::lock_guard lock(state().mutex);
    ++state().receive.metadataFreed;
}

FOURCLIP_FAKE_NDI_EXPORT bool NDIlib_recv_set_tally(RecvInstance, const Tally *tally)
{
    std::lock_guard lock(state().mutex);
    FakeNdiReceive &receive = state().receive;
    ++receive.tallyCalls;
    if (tally) {
        receive.tallyProgram = tally->onProgram;
        receive.tallyPreview = tally->onPreview;
    }
    return true;
}

// Inspeção e configuração pelo teste.

FOURCLIP_FAKE_NDI_EXPORT void fourclip_fake_ndi_reset()
{
    std::lock_guard lock(state().mutex);
    FakeState &fake = state();
    fake.cpuSupported = true;
    fake.initializeCalls = fake.destroyCalls = 0;
    fake.sendersCreated = fake.sendersDestroyed = 0;
    fake.videoFrames = fake.audioFrames = 0;
    fake.lastSenderName.clear();
    fake.lastVideo = {};
    fake.lastAudio = {};
    fake.holdVideo = false;
    fake.sources.clear();
    fake.findersCreated = fake.findersDestroyed = 0;
    fake.lastReceiverSource.clear();
    fake.receive = {};
    fake.released.notify_all();
}

// As fontes "na rede": `names[i]` com `addresses[i]` (nulo ou vazio = sem endereço).
FOURCLIP_FAKE_NDI_EXPORT void fourclip_fake_ndi_set_sources(const char *const *names, const char *const *addresses, int count)
{
    std::lock_guard lock(state().mutex);
    auto &sources = state().sources;
    sources.clear();
    for (int index = 0; index < count; ++index) {
        const char *address = addresses ? addresses[index] : nullptr;
        sources.emplace_back(names[index] ? names[index] : "", address ? address : "");
    }
}

FOURCLIP_FAKE_NDI_EXPORT int fourclip_fake_ndi_finders_created()
{
    return valueOf(&FakeState::findersCreated);
}

FOURCLIP_FAKE_NDI_EXPORT int fourclip_fake_ndi_finders_destroyed()
{
    return valueOf(&FakeState::findersDestroyed);
}

FOURCLIP_FAKE_NDI_EXPORT void fourclip_fake_ndi_receive(FakeNdiReceive *out)
{
    std::lock_guard lock(state().mutex);
    if (out)
        *out = state().receive;
}

// Copia a fonte do último receiver criado para `buffer` (terminado em zero, cortado em `size`).
FOURCLIP_FAKE_NDI_EXPORT void fourclip_fake_ndi_last_receiver_source(char *buffer, int size)
{
    std::lock_guard lock(state().mutex);
    if (!buffer || size <= 0)
        return;
    const std::string &name = state().lastReceiverSource;
    const std::size_t length = std::min(name.size(), std::size_t(size - 1));
    std::memcpy(buffer, name.data(), length);
    buffer[length] = '\0';
}

FOURCLIP_FAKE_NDI_EXPORT void fourclip_fake_ndi_set_cpu_supported(bool supported)
{
    std::lock_guard lock(state().mutex);
    state().cpuSupported = supported;
}

FOURCLIP_FAKE_NDI_EXPORT int fourclip_fake_ndi_initialize_calls()
{
    return valueOf(&FakeState::initializeCalls);
}

FOURCLIP_FAKE_NDI_EXPORT int fourclip_fake_ndi_destroy_calls()
{
    return valueOf(&FakeState::destroyCalls);
}

FOURCLIP_FAKE_NDI_EXPORT int fourclip_fake_ndi_senders_created()
{
    return valueOf(&FakeState::sendersCreated);
}

FOURCLIP_FAKE_NDI_EXPORT int fourclip_fake_ndi_senders_destroyed()
{
    return valueOf(&FakeState::sendersDestroyed);
}

FOURCLIP_FAKE_NDI_EXPORT int fourclip_fake_ndi_held_video()
{
    return valueOf(&FakeState::heldVideo);
}

// Copia o nome do último sender criado para `buffer` (terminado em zero, cortado em `size`).
FOURCLIP_FAKE_NDI_EXPORT void fourclip_fake_ndi_last_sender_name(char *buffer, int size)
{
    std::lock_guard lock(state().mutex);
    if (!buffer || size <= 0)
        return;
    const std::string &name = state().lastSenderName;
    const std::size_t length = std::min(name.size(), std::size_t(size - 1));
    std::memcpy(buffer, name.data(), length);
    buffer[length] = '\0';
}

FOURCLIP_FAKE_NDI_EXPORT void fourclip_fake_ndi_last_video(FakeNdiVideo *out)
{
    std::lock_guard lock(state().mutex);
    if (out)
        *out = state().lastVideo;
}

FOURCLIP_FAKE_NDI_EXPORT void fourclip_fake_ndi_last_audio(FakeNdiAudio *out)
{
    std::lock_guard lock(state().mutex);
    if (out)
        *out = state().lastAudio;
}

FOURCLIP_FAKE_NDI_EXPORT void fourclip_fake_ndi_hold_video(bool hold)
{
    std::lock_guard lock(state().mutex);
    state().holdVideo = hold;
    state().released.notify_all();
}
