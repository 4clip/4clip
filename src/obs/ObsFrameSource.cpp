#include "ObsFrameSource.h"

#include <QtGlobal>

#include <atomic>
#include <cstring>

namespace fourclip {

namespace {

constexpr const char *TypeId = "fourclip_still_frame";
constexpr const char *BoundsWidthKey = "bounds_width";
constexpr const char *BoundsHeightKey = "bounds_height";
constexpr uint32_t BytesPerPixel = 4;

static_assert(Q_BYTE_ORDER == Q_LITTLE_ENDIAN, "ARGB32 do QImage só é BGRA na memória no little-endian");

struct Source
{
    std::shared_ptr<StillFrame> frame;
    gs_texture_t *texture = nullptr; // só na thread de vídeo
    std::atomic<uint32_t> width{0};
    std::atomic<uint32_t> height{0};
};

void *create(obs_data_t *settings, obs_source_t *)
{
    const QSize bounds(int(obs_data_get_int(settings, BoundsWidthKey)),
                       int(obs_data_get_int(settings, BoundsHeightKey)));
    auto *source = new Source;
    source->frame = StillFrame::create(bounds);
    return source;
}

void destroy(void *data)
{
    auto *source = static_cast<Source *>(data);
    obs_enter_graphics();
    gs_texture_destroy(source->texture);
    obs_leave_graphics();
    delete source;
}

// Com o contexto gráfico. Mesmo tamanho: copia na textura que já existe (sem alocar de novo).
void upload(Source &source, const QImage &image)
{
    const auto width = uint32_t(image.width());
    const auto height = uint32_t(image.height());
    const bool sameSize = source.texture && gs_texture_get_width(source.texture) == width
                          && gs_texture_get_height(source.texture) == height;
    if (!sameSize) {
        gs_texture_destroy(source.texture);
        source.texture = image.isNull() ? nullptr : gs_texture_create(width, height, GS_BGRA, 1, nullptr, GS_DYNAMIC);
    }
    if (source.texture)
        gs_texture_set_image(source.texture, image.constBits(), uint32_t(image.bytesPerLine()), false);
    const bool shown = source.texture != nullptr;
    source.width = shown ? width : 0;
    source.height = shown ? height : 0;
}

// Na thread de vídeo, antes do desenho do quadro: a cena já vê o tamanho novo ao desenhar.
void tick(void *data, float)
{
    auto *source = static_cast<Source *>(data);
    const std::optional<QImage> image = source->frame->takePending();
    if (!image)
        return;
    Q_ASSERT(image->isNull() || uint32_t(image->bytesPerLine()) >= uint32_t(image->width()) * BytesPerPixel);
    obs_enter_graphics();
    upload(*source, *image);
    obs_leave_graphics();
}

// Como o image_source: alfa premultiplicado e o mesmo tratamento de sRGB, para a imagem sair igual.
void render(void *data, gs_effect_t *effect)
{
    const auto *source = static_cast<const Source *>(data);
    if (!source->texture)
        return;
    const bool previous = gs_framebuffer_srgb_enabled();
    gs_enable_framebuffer_srgb(true);
    gs_blend_state_push();
    gs_blend_function(GS_BLEND_ONE, GS_BLEND_INVSRCALPHA);
    gs_effect_set_texture_srgb(gs_effect_get_param_by_name(effect, "image"), source->texture);
    gs_draw_sprite(source->texture, 0, source->width, source->height);
    gs_blend_state_pop();
    gs_enable_framebuffer_srgb(previous);
}

// A libobs esquece os tipos registrados no obs_shutdown (os testes iniciam mais de uma vez):
// confere na lista em vez de guardar um "já registrei".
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
    info.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_SRGB;
    info.get_name = [](void *) { return "4clip · imagem"; };
    info.create = create;
    info.destroy = destroy;
    info.video_tick = tick;
    info.video_render = render;
    info.get_width = [](void *data) { return static_cast<Source *>(data)->width.load(); };
    info.get_height = [](void *data) { return static_cast<Source *>(data)->height.load(); };
    obs_register_source(&info);
}

} // namespace

namespace ObsFrameSource {

OBSSourceAutoRelease create(const QString &name, QSize bounds)
{
    registerType();
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_int(settings, BoundsWidthKey, bounds.width());
    obs_data_set_int(settings, BoundsHeightKey, bounds.height());
    return obs_source_create_private(TypeId, name.toUtf8().constData(), settings);
}

std::shared_ptr<StillFrame> frameOf(obs_source_t *source)
{
    if (!source || std::strcmp(obs_source_get_id(source), TypeId) != 0)
        return nullptr;
    return static_cast<Source *>(obs_obj_get_data(source))->frame;
}

} // namespace ObsFrameSource
} // namespace fourclip
