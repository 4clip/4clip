#include "ObsBlackFade.h"

#include "BlackFade.h"

#include <graphics/vec4.h>

#include <atomic>
#include <cstring>
#include <mutex>

namespace fourclip {

namespace {

constexpr const char *TypeId = "fourclip_black_fade";
constexpr const char *WidthKey = "width";
constexpr const char *HeightKey = "height";
constexpr double MsPerSecond = 1000.0;

struct Source
{
    std::mutex lock; // fadeTo vem da thread do Qt; tick e desenho, da de vídeo
    BlackFade fade;
    std::atomic<uint32_t> width{0};
    std::atomic<uint32_t> height{0};
};

Source *dataOf(obs_source_t *source)
{
    if (!source || std::strcmp(obs_source_get_id(source), TypeId) != 0)
        return nullptr;
    return static_cast<Source *>(obs_obj_get_data(source));
}

void update(void *data, obs_data_t *settings)
{
    auto *source = static_cast<Source *>(data);
    source->width = uint32_t(obs_data_get_int(settings, WidthKey));
    source->height = uint32_t(obs_data_get_int(settings, HeightKey));
}

void *create(obs_data_t *settings, obs_source_t *)
{
    auto *source = new Source;
    update(source, settings);
    return source;
}

void tick(void *data, float seconds)
{
    auto *source = static_cast<Source *>(data);
    const std::lock_guard guard(source->lock);
    source->fade.advance(double(seconds) * MsPerSecond);
}

// Como o color_source: o efeito sólido, com o sRGB do quadro.
void render(void *data, gs_effect_t *)
{
    auto *source = static_cast<Source *>(data);
    float level = 0.0f;
    {
        const std::lock_guard guard(source->lock);
        level = float(source->fade.level());
    }
    if (level <= 0.0f)
        return;
    const bool linearSrgb = gs_get_color_space() != GS_CS_SRGB;
    const bool previous = gs_framebuffer_srgb_enabled();
    gs_enable_framebuffer_srgb(linearSrgb);
    gs_effect_t *effect = obs_get_base_effect(OBS_EFFECT_SOLID);
    vec4 black;
    vec4_set(&black, 0.0f, 0.0f, 0.0f, level);
    gs_effect_set_vec4(gs_effect_get_param_by_name(effect, "color"), &black);
    while (gs_effect_loop(effect, "Solid"))
        gs_draw_sprite(nullptr, 0, source->width, source->height);
    gs_enable_framebuffer_srgb(previous);
}

// A libobs esquece os tipos registrados no obs_shutdown (os testes iniciam mais de uma vez).
bool isRegistered()
{
    const char *type = nullptr;
    for (size_t index = 0; obs_enum_input_types(index, &type); ++index) {
        if (std::strcmp(type, TypeId) == 0)
            return true;
    }
    return false;
}

void registerType()
{
    if (isRegistered())
        return;
    obs_source_info info{};
    info.id = TypeId;
    info.type = OBS_SOURCE_TYPE_INPUT;
    info.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_CUSTOM_DRAW | OBS_SOURCE_SRGB;
    info.get_name = [](void *) { return "4clip · preto do FTB"; };
    info.create = create;
    info.destroy = [](void *data) { delete static_cast<Source *>(data); };
    info.update = update;
    info.video_tick = tick;
    info.video_render = render;
    info.get_width = [](void *data) { return static_cast<Source *>(data)->width.load(); };
    info.get_height = [](void *data) { return static_cast<Source *>(data)->height.load(); };
    obs_register_source(&info);
}

OBSDataAutoRelease sizeSettings(const VideoFormat &format)
{
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_int(settings, WidthKey, format.width);
    obs_data_set_int(settings, HeightKey, format.height);
    return settings;
}

} // namespace

namespace ObsBlackFade {

OBSSourceAutoRelease create(const VideoFormat &format)
{
    registerType();
    return obs_source_create_private(TypeId, "4clip · preto", sizeSettings(format));
}

void fadeTo(obs_source_t *source, bool black)
{
    if (Source *data = dataOf(source)) {
        const std::lock_guard guard(data->lock);
        data->fade.fadeTo(black ? 1.0 : 0.0);
    }
}

void resize(obs_source_t *source, const VideoFormat &format)
{
    if (source)
        obs_source_update(source, sizeSettings(format));
}

double level(obs_source_t *source)
{
    Source *data = dataOf(source);
    if (!data)
        return 0.0;
    const std::lock_guard guard(data->lock);
    return data->fade.level();
}

} // namespace ObsBlackFade
} // namespace fourclip
