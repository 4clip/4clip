#include "ObsThumbnails.h"

#include "Engine.h"
#include "ThumbnailSizes.h"

#include <graphics/vec4.h>

#include <set>

namespace fourclip {

namespace {

// Entra no contexto gráfico da libobs pelo tempo de vida do objeto.
class GraphicsScope
{
public:
    GraphicsScope() { obs_enter_graphics(); }
    ~GraphicsScope() { obs_leave_graphics(); }
    GraphicsScope(const GraphicsScope &) = delete;
    GraphicsScope &operator=(const GraphicsScope &) = delete;
};

} // namespace

ObsThumbnails::ObsThumbnails(QSize canvas, double pixelRatio)
    : m_canvas(canvas)
    , m_pixelRatio(pixelRatio)
{
}

void ObsThumbnails::setCanvas(QSize canvas)
{
    if (canvas == m_canvas)
        return;
    m_canvas = canvas;
    const QList<int> current = keys();
    setKeys({}); // as texturas antigas têm o tamanho velho
    setKeys(current);
}

bool ObsThumbnails::isEmpty() const
{
    const QMutexLocker lock(&m_slotsMutex);
    return m_slots.empty();
}

ObsThumbnails::~ObsThumbnails()
{
    setKeys({});
}

void ObsThumbnails::setKeys(const QList<int> &keys)
{
    const std::set<int> wanted(keys.cbegin(), keys.cend());
    const QMutexLocker lock(&m_slotsMutex);
    GraphicsScope graphics;

    for (auto it = m_slots.begin(); it != m_slots.end();) {
        if (wanted.count(it->first) == 0) {
            destroySlot(it->second);
            it = m_slots.erase(it);
        } else {
            ++it;
        }
    }
    for (int key : wanted) {
        if (m_slots.count(key) == 0)
            m_slots.emplace(key, createSlot(key));
    }
}

QList<int> ObsThumbnails::keys() const
{
    const QMutexLocker lock(&m_slotsMutex);
    QList<int> keys;
    for (const auto &[key, slot] : m_slots)
        keys.append(key);
    return keys;
}

QList<QPair<int, QImage>> ObsThumbnails::capture(const SourceForKey &sourceFor, const QList<int> &due)
{
    QList<QPair<int, QImage>> frames;
    const QMutexLocker lock(&m_slotsMutex);
    GraphicsScope graphics;
    for (auto &[key, slot] : m_slots) {
        QImage image = read(slot);
        if (!image.isNull())
            frames.append({key, std::move(image)});
        if (due.contains(key))
            render(slot, key, key == ProgramThumbnailKey ? nullptr : sourceFor(key));
    }
    return frames;
}

ObsThumbnails::Slot ObsThumbnails::createSlot(int key) const
{
    Slot slot;
    slot.size = ThumbnailSizes::forKey(key, m_canvas, m_pixelRatio);
    slot.render = gs_texrender_create(GS_BGRA, GS_ZS_NONE);
    slot.stage = gs_stagesurface_create(static_cast<uint32_t>(slot.size.width()),
                                        static_cast<uint32_t>(slot.size.height()), GS_BGRA);
    return slot;
}

void ObsThumbnails::destroySlot(Slot &slot)
{
    gs_stagesurface_destroy(slot.stage);
    gs_texrender_destroy(slot.render);
    slot = {};
}

QImage ObsThumbnails::read(Slot &slot)
{
    if (!slot.staged)
        return {};
    slot.staged = false; // lida uma vez: até desenhar de novo, não há quadro novo

    uint8_t *data = nullptr;
    uint32_t lineSize = 0;
    if (!gs_stagesurface_map(slot.stage, &data, &lineSize))
        return {};
    // BGRA em memória = QImage::Format_RGB32 no little-endian (o alfa é ignorado).
    QImage image = QImage(data, slot.size.width(), slot.size.height(), static_cast<qsizetype>(lineSize),
                          QImage::Format_RGB32)
                       .copy();
    gs_stagesurface_unmap(slot.stage);
    return image;
}

void ObsThumbnails::render(Slot &slot, int key, obs_source_t *source) const
{
    obs_video_info video = {};
    if (!obs_get_video_info(&video))
        return;

    gs_texrender_reset(slot.render);
    if (!gs_texrender_begin(slot.render, static_cast<uint32_t>(slot.size.width()),
                            static_cast<uint32_t>(slot.size.height())))
        return;

    vec4 black;
    vec4_set(&black, 0.0f, 0.0f, 0.0f, 1.0f);
    gs_clear(GS_CLEAR_COLOR, &black, 0.0f, 0);
    gs_ortho(0.0f, static_cast<float>(video.base_width), 0.0f, static_cast<float>(video.base_height), -100.0f,
             100.0f);

    gs_blend_state_push();
    gs_blend_function(GS_BLEND_ONE, GS_BLEND_INVSRCALPHA);
    if (key == ProgramThumbnailKey)
        obs_render_main_texture();
    else if (source)
        obs_source_video_render(source);
    gs_blend_state_pop();

    gs_texrender_end(slot.render);
    gs_stage_texture(slot.stage, gs_texrender_get_texture(slot.render));
    slot.staged = true;
}

} // namespace fourclip
