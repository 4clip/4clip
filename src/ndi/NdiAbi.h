#pragma once

// Declarações próprias do C API do NDI que o 4clip usa, escritas à mão (sem copiar os headers do
// SDK): nomes, assinaturas e layouts de uma interface binária pública. O runtime é carregado em
// execução (NdiLibrary), então nada aqui linka com a libndi. Tipos C puros, sem inicializadores
// que mudem o layout. Com -DFOURCLIP_NDI_SDK_DIR o NdiAbiCheck.cpp confere tudo contra o SDK.

#include <cstddef>
#include <cstdint>

namespace fourclip::ndi {

// Opacos.
struct SendInstanceTag;
struct FindInstanceTag;
struct RecvInstanceTag;
using SendInstance = SendInstanceTag *;
using FindInstance = FindInstanceTag *;
using RecvInstance = RecvInstanceTag *;

constexpr std::int32_t fourCc(char a, char b, char c, char d)
{
    return static_cast<std::int32_t>(std::uint32_t(std::uint8_t(a)) | std::uint32_t(std::uint8_t(b)) << 8
                                     | std::uint32_t(std::uint8_t(c)) << 16 | std::uint32_t(std::uint8_t(d)) << 24);
}

// Enums do C: 4 bytes.
enum VideoFourCc : std::int32_t {
    FourCcUyvy = fourCc('U', 'Y', 'V', 'Y'),
    FourCcBgra = fourCc('B', 'G', 'R', 'A'),
    FourCcBgrx = fourCc('B', 'G', 'R', 'X'),
};
enum AudioFourCc : std::int32_t { FourCcFltp = fourCc('F', 'L', 'T', 'p') }; // 'p' minúsculo
enum FrameFormat : std::int32_t { FrameInterleaved = 0, FrameProgressive = 1 };
enum FrameType : std::int32_t {
    FrameNone = 0,
    FrameVideo = 1,
    FrameAudio = 2,
    FrameMetadata = 3,
    FrameError = 4,
    FrameStatusChange = 100,
};
enum RecvColor : std::int32_t { ColorBgrxBgra = 0, ColorUyvyBgra = 1 };
enum RecvBandwidth : std::int32_t { BandwidthLowest = 0, BandwidthHighest = 100 };
constexpr std::int64_t TimecodeSynthesize = INT64_MAX;

struct Source
{
    const char *name;
    const char *urlAddress; // union url/ip no C: um ponteiro
};
struct SendCreate
{
    const char *name;
    const char *groups;
    bool clockVideo;
    bool clockAudio;
};
struct FindCreate
{
    bool showLocalSources;
    const char *groups;
    const char *extraIps;
};
struct RecvCreateV3
{
    Source source;
    RecvColor color;
    RecvBandwidth bandwidth;
    bool allowVideoFields;
    const char *recvName;
};
struct Tally
{
    bool onProgram;
    bool onPreview;
};

struct VideoFrameV2
{
    int xres;
    int yres;
    VideoFourCc fourCc;
    int frameRateN;
    int frameRateD;
    float pictureAspectRatio;
    FrameFormat frameFormat;
    std::int64_t timecode;
    std::uint8_t *data;
    int lineStrideBytes; // union stride/data_size no C
    const char *metadata;
    std::int64_t timestamp;
};
struct AudioFrameV3
{
    int sampleRate;
    int channels;
    int samples;
    std::int64_t timecode;
    AudioFourCc fourCc;
    std::uint8_t *data;
    int channelStrideBytes; // union stride/data_size no C
    const char *metadata;
    std::int64_t timestamp;
};
struct MetadataFrame
{
    int length;
    std::int64_t timecode;
    char *data;
};

// Layout esperado em 64 bits (Apple/Linux/Windows x64).
static_assert(sizeof(VideoFrameV2) == 72 && offsetof(VideoFrameV2, timecode) == 32
              && offsetof(VideoFrameV2, data) == 40 && offsetof(VideoFrameV2, timestamp) == 64);
static_assert(sizeof(AudioFrameV3) == 64 && offsetof(AudioFrameV3, timecode) == 16
              && offsetof(AudioFrameV3, data) == 32 && offsetof(AudioFrameV3, timestamp) == 56);
static_assert(sizeof(Source) == 16 && sizeof(Tally) == 2);

// Funções exportadas pela libndi (nome do símbolo no comentário).
using InitializeFn = bool (*)();                                       // NDIlib_initialize
using DestroyFn = void (*)();                                          // NDIlib_destroy
using VersionFn = const char *(*)();                                   // NDIlib_version
using SupportedCpuFn = bool (*)();                                     // NDIlib_is_supported_CPU
using SendCreateFn = SendInstance (*)(const SendCreate *);             // NDIlib_send_create
using SendDestroyFn = void (*)(SendInstance);                          // NDIlib_send_destroy
using SendVideoFn = void (*)(SendInstance, const VideoFrameV2 *);      // NDIlib_send_send_video_v2
using SendAudioFn = void (*)(SendInstance, const AudioFrameV3 *);      // NDIlib_send_send_audio_v3
using SendConnectionsFn = int (*)(SendInstance, std::uint32_t);        // NDIlib_send_get_no_connections
using SendSourceNameFn = const Source *(*)(SendInstance);              // NDIlib_send_get_source_name
using FindCreateFn = FindInstance (*)(const FindCreate *);             // NDIlib_find_create_v2
using FindDestroyFn = void (*)(FindInstance);                          // NDIlib_find_destroy
using FindSourcesFn = const Source *(*)(FindInstance, std::uint32_t *); // NDIlib_find_get_current_sources
using RecvCreateFn = RecvInstance (*)(const RecvCreateV3 *);           // NDIlib_recv_create_v3
using RecvDestroyFn = void (*)(RecvInstance);                          // NDIlib_recv_destroy
using RecvCaptureFn = FrameType (*)(RecvInstance, VideoFrameV2 *, AudioFrameV3 *, MetadataFrame *,
                                    std::uint32_t);                    // NDIlib_recv_capture_v3
using RecvFreeVideoFn = void (*)(RecvInstance, const VideoFrameV2 *);  // NDIlib_recv_free_video_v2
using RecvFreeAudioFn = void (*)(RecvInstance, const AudioFrameV3 *);  // NDIlib_recv_free_audio_v3
using RecvFreeMetadataFn = void (*)(RecvInstance, const MetadataFrame *); // NDIlib_recv_free_metadata
using RecvSetTallyFn = bool (*)(RecvInstance, const Tally *);          // NDIlib_recv_set_tally

// A tabela de funções resolvida por NdiLibrary. Ponteiro nulo = símbolo ausente (só os
// opcionais podem ficar nulos num runtime pronto).
struct NdiApi
{
    InitializeFn initialize = nullptr;
    DestroyFn destroy = nullptr;
    VersionFn version = nullptr;
    SupportedCpuFn supportedCpu = nullptr;
    SendCreateFn sendCreate = nullptr;
    SendDestroyFn sendDestroy = nullptr;
    SendVideoFn sendVideo = nullptr;
    SendAudioFn sendAudio = nullptr;
    SendConnectionsFn sendConnections = nullptr;
    SendSourceNameFn sendSourceName = nullptr;
    FindCreateFn findCreate = nullptr;
    FindDestroyFn findDestroy = nullptr;
    FindSourcesFn findSources = nullptr;
    RecvCreateFn recvCreate = nullptr;
    RecvDestroyFn recvDestroy = nullptr;
    RecvCaptureFn recvCapture = nullptr;
    RecvFreeVideoFn recvFreeVideo = nullptr;
    RecvFreeAudioFn recvFreeAudio = nullptr;
    RecvFreeMetadataFn recvFreeMetadata = nullptr;
    RecvSetTallyFn recvSetTally = nullptr;
};

} // namespace fourclip::ndi
