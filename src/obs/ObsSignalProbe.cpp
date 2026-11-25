#include "ObsSignalProbe.h"

#include <obs.hpp>

#include <atomic>
#include <cstring>

namespace fourclip {

namespace {

constexpr const char *ProbeId = "fourclip_signal_probe";

struct Counter
{
    std::atomic<uint64_t> frames{0};
};

obs_source_frame *countVideo(void *data, obs_source_frame *frame)
{
    static_cast<Counter *>(data)->frames.fetch_add(1, std::memory_order_relaxed);
    return frame;
}

obs_audio_data *countAudio(void *data, obs_audio_data *audio)
{
    static_cast<Counter *>(data)->frames.fetch_add(1, std::memory_order_relaxed);
    return audio;
}

// A libobs esquece os tipos registrados no obs_shutdown (os testes iniciam mais de uma vez):
// confere na lista em vez de guardar um "já registrei".
bool isRegistered()
{
    const char *type = nullptr;
    for (size_t index = 0; obs_enum_filter_types(index, &type); ++index) {
        if (std::strcmp(type, ProbeId) == 0)
            return true;
    }
    return false;
}

} // namespace

void ObsSignalProbe::registerType()
{
    if (isRegistered())
        return;
    obs_source_info info{};
    info.id = ProbeId;
    info.type = OBS_SOURCE_TYPE_FILTER;
    info.output_flags = OBS_SOURCE_ASYNC_VIDEO | OBS_SOURCE_AUDIO | OBS_SOURCE_CAP_DISABLED;
    info.get_name = [](void *) { return "4clip · sinal"; };
    info.create = [](obs_data_t *, obs_source_t *) -> void * { return new Counter; };
    info.destroy = [](void *data) { delete static_cast<Counter *>(data); };
    info.filter_video = countVideo;
    info.filter_audio = countAudio;
    obs_register_source(&info);
}

void ObsSignalProbe::attach(obs_source_t *source)
{
    if (!source)
        return;
    registerType();
    OBSSourceAutoRelease probe = obs_source_create_private(ProbeId, FilterName, nullptr);
    if (probe)
        obs_source_filter_add(source, probe);
}

std::optional<uint64_t> ObsSignalProbe::frames(obs_source_t *source)
{
    OBSSourceAutoRelease probe = source ? obs_source_get_filter_by_name(source, FilterName) : nullptr;
    if (!probe || std::strcmp(obs_source_get_id(probe), ProbeId) != 0)
        return std::nullopt;
    return static_cast<Counter *>(obs_obj_get_data(probe))->frames.load(std::memory_order_relaxed);
}

} // namespace fourclip
