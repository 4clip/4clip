// Runtime do NDI de mentira para os testes: exporta as mesmas funções NDIlib_* que o Take
// resolve (NdiLibrary), com as declarações do NdiAbi.h, e guarda o que foi chamado num estado
// global. O teste inspeciona e configura pelas funções take_fake_ndi_* (FakeNdiControl.h). Nunca
// fica num caminho que o app procura. Sem Qt: é uma biblioteca C++ simples.
//
// Com TAKE_FAKE_NDI_WITHOUT_AUDIO_V3, falta NDIlib_send_send_audio_v3: um runtime "antigo", que
// o Take precisa recusar como incompleto. As funções do input (find/recv) entram com o input NDI.
//
// take_fake_ndi_hold_video(true) faz o envio de vídeo esperar até ser solto: é como o teste
// "para" a thread de envio do NdiSendWorker para encher a fila.

#include "FakeNdiRecords.h"
#include "NdiAbi.h"

#include <algorithm>
#include <condition_variable>
#include <cstring>
#include <mutex>
#include <string>

#if defined(_WIN32)
#define TAKE_FAKE_NDI_EXPORT extern "C" __declspec(dllexport)
#else
#define TAKE_FAKE_NDI_EXPORT extern "C" __attribute__((visibility("default")))
#endif

using namespace take::ndi;
using take::test::FakeNdiAudio;
using take::test::FakeNdiVideo;

struct take::ndi::SendInstanceTag
{
    std::string name;
    Source source;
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

TAKE_FAKE_NDI_EXPORT bool NDIlib_initialize()
{
    bump(&FakeState::initializeCalls);
    return true;
}

TAKE_FAKE_NDI_EXPORT void NDIlib_destroy()
{
    bump(&FakeState::destroyCalls);
}

TAKE_FAKE_NDI_EXPORT const char *NDIlib_version()
{
    return "Fake NDI 6.0 (testes do Take)";
}

TAKE_FAKE_NDI_EXPORT bool NDIlib_is_supported_CPU()
{
    std::lock_guard lock(state().mutex);
    return state().cpuSupported;
}

TAKE_FAKE_NDI_EXPORT SendInstance NDIlib_send_create(const SendCreate *create)
{
    auto *sender = new SendInstanceTag{create && create->name ? create->name : "", {}};
    sender->source = {sender->name.c_str(), nullptr};
    std::lock_guard lock(state().mutex);
    ++state().sendersCreated;
    state().lastSenderName = sender->name;
    return sender;
}

TAKE_FAKE_NDI_EXPORT void NDIlib_send_destroy(SendInstance sender)
{
    bump(&FakeState::sendersDestroyed);
    delete sender;
}

namespace {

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
    }
    return video;
}

FakeNdiAudio recordOf(const AudioFrameV3 &frame, int count)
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
        if (frame.channels > 1)
            std::memcpy(&audio.firstRight, frame.data + frame.channelStrideBytes, sizeof(float));
    }
    return audio;
}

} // namespace

TAKE_FAKE_NDI_EXPORT void NDIlib_send_send_video_v2(SendInstance, const VideoFrameV2 *frame)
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

#ifndef TAKE_FAKE_NDI_WITHOUT_AUDIO_V3
TAKE_FAKE_NDI_EXPORT void NDIlib_send_send_audio_v3(SendInstance, const AudioFrameV3 *frame)
{
    std::lock_guard lock(state().mutex);
    ++state().audioFrames;
    if (frame)
        state().lastAudio = recordOf(*frame, state().audioFrames);
}
#endif

TAKE_FAKE_NDI_EXPORT int NDIlib_send_get_no_connections(SendInstance, std::uint32_t)
{
    return 0;
}

TAKE_FAKE_NDI_EXPORT const Source *NDIlib_send_get_source_name(SendInstance sender)
{
    return sender ? &sender->source : nullptr;
}

// Inspeção e configuração pelo teste.

TAKE_FAKE_NDI_EXPORT void take_fake_ndi_reset()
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
    fake.released.notify_all();
}

TAKE_FAKE_NDI_EXPORT void take_fake_ndi_set_cpu_supported(bool supported)
{
    std::lock_guard lock(state().mutex);
    state().cpuSupported = supported;
}

TAKE_FAKE_NDI_EXPORT int take_fake_ndi_initialize_calls()
{
    return valueOf(&FakeState::initializeCalls);
}

TAKE_FAKE_NDI_EXPORT int take_fake_ndi_destroy_calls()
{
    return valueOf(&FakeState::destroyCalls);
}

TAKE_FAKE_NDI_EXPORT int take_fake_ndi_senders_created()
{
    return valueOf(&FakeState::sendersCreated);
}

TAKE_FAKE_NDI_EXPORT int take_fake_ndi_senders_destroyed()
{
    return valueOf(&FakeState::sendersDestroyed);
}

TAKE_FAKE_NDI_EXPORT int take_fake_ndi_held_video()
{
    return valueOf(&FakeState::heldVideo);
}

// Copia o nome do último sender criado para `buffer` (terminado em zero, cortado em `size`).
TAKE_FAKE_NDI_EXPORT void take_fake_ndi_last_sender_name(char *buffer, int size)
{
    std::lock_guard lock(state().mutex);
    if (!buffer || size <= 0)
        return;
    const std::string &name = state().lastSenderName;
    const std::size_t length = std::min(name.size(), std::size_t(size - 1));
    std::memcpy(buffer, name.data(), length);
    buffer[length] = '\0';
}

TAKE_FAKE_NDI_EXPORT void take_fake_ndi_last_video(FakeNdiVideo *out)
{
    std::lock_guard lock(state().mutex);
    if (out)
        *out = state().lastVideo;
}

TAKE_FAKE_NDI_EXPORT void take_fake_ndi_last_audio(FakeNdiAudio *out)
{
    std::lock_guard lock(state().mutex);
    if (out)
        *out = state().lastAudio;
}

TAKE_FAKE_NDI_EXPORT void take_fake_ndi_hold_video(bool hold)
{
    std::lock_guard lock(state().mutex);
    state().holdVideo = hold;
    state().released.notify_all();
}
