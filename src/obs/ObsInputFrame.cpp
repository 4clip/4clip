#include "ObsInputFrame.h"

#include <graphics/vec4.h>

#include <vector>

namespace fourclip {
namespace ObsInputFrame {

namespace {

constexpr const char *MirrorName = "4clip · conta-gotas";

// Um item da cena conteúdo como ele aparece: a fonte (com referência) e onde ela fica.
struct ItemCopy
{
    OBSSource source;
    obs_transform_info transform = {};
    obs_sceneitem_crop crop = {};
    obs_scale_type scale = OBS_SCALE_BICUBIC;
};

bool collectItem(obs_scene_t *, obs_sceneitem_t *item, void *param)
{
    if (!obs_sceneitem_visible(item))
        return true;
    ItemCopy copy;
    copy.source = obs_sceneitem_get_source(item);
    obs_sceneitem_get_info2(item, &copy.transform);
    obs_sceneitem_get_crop(item, &copy.crop);
    copy.scale = obs_sceneitem_get_scale_filter(item);
    static_cast<std::vector<ItemCopy> *>(param)->push_back(copy);
    return true;
}

// Cena privada com as mesmas fontes da cena conteúdo, na mesma ordem e posição, sem filtros.
// A cópia é feita fora do enum: adicionar itens pede a trava de outra cena.
OBSSceneAutoRelease mirrorOf(obs_scene_t *content)
{
    std::vector<ItemCopy> items;
    obs_scene_enum_items(content, collectItem, &items);
    OBSSceneAutoRelease mirror = obs_scene_create_private(MirrorName);
    for (const ItemCopy &copy : items) {
        obs_sceneitem_t *item = obs_scene_add(mirror, copy.source);
        if (!item)
            continue;
        obs_sceneitem_set_info2(item, &copy.transform);
        obs_sceneitem_set_crop(item, &copy.crop);
        obs_sceneitem_set_scale_filter(item, copy.scale);
    }
    return mirror;
}

// Entra no contexto gráfico da libobs pelo tempo de vida do objeto.
class GraphicsScope
{
public:
    GraphicsScope() { obs_enter_graphics(); }
    ~GraphicsScope() { obs_leave_graphics(); }
    GraphicsScope(const GraphicsScope &) = delete;
    GraphicsScope &operator=(const GraphicsScope &) = delete;
};

bool renderInto(gs_texrender_t *render, obs_source_t *source, QSize size, const obs_video_info &video)
{
    if (!gs_texrender_begin(render, static_cast<uint32_t>(size.width()), static_cast<uint32_t>(size.height())))
        return false;
    vec4 black;
    vec4_set(&black, 0.0f, 0.0f, 0.0f, 1.0f);
    gs_clear(GS_CLEAR_COLOR, &black, 0.0f, 0);
    gs_ortho(0.0f, static_cast<float>(video.base_width), 0.0f, static_cast<float>(video.base_height), -100.0f,
             100.0f);
    gs_blend_state_push();
    gs_blend_function(GS_BLEND_ONE, GS_BLEND_INVSRCALPHA);
    obs_source_video_render(source);
    gs_blend_state_pop();
    gs_texrender_end(render);
    return true;
}

QImage readStage(gs_stagesurf_t *stage, QSize size)
{
    uint8_t *data = nullptr;
    uint32_t lineSize = 0;
    if (!gs_stagesurface_map(stage, &data, &lineSize))
        return {};
    // BGRA em memória = QImage::Format_RGB32 no little-endian (o alfa é ignorado).
    QImage image = QImage(data, size.width(), size.height(), static_cast<qsizetype>(lineSize), QImage::Format_RGB32)
                       .copy();
    gs_stagesurface_unmap(stage);
    return image;
}

} // namespace

QImage capture(obs_scene_t *content, QSize size)
{
    obs_video_info video = {};
    if (!content || size.isEmpty() || !obs_get_video_info(&video))
        return {};
    OBSSceneAutoRelease mirror = mirrorOf(content);

    GraphicsScope graphics;
    gs_texrender_t *render = gs_texrender_create(GS_BGRA, GS_ZS_NONE);
    gs_stagesurf_t *stage =
        gs_stagesurface_create(static_cast<uint32_t>(size.width()), static_cast<uint32_t>(size.height()), GS_BGRA);
    QImage image;
    if (render && stage && renderInto(render, obs_scene_get_source(mirror), size, video)) {
        gs_stage_texture(stage, gs_texrender_get_texture(render));
        image = readStage(stage, size);
    }
    gs_stagesurface_destroy(stage);
    gs_texrender_destroy(render);
    return image;
}

} // namespace ObsInputFrame
} // namespace fourclip
