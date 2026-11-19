// Compilado como Objective-C++ no macOS: gs_window guarda a NSView como `id`.
#include "ObsDisplays.h"

#include <algorithm>
#include <vector>

namespace take {

namespace {

constexpr uint32_t BackgroundColor = 0x000000;

gs_init_data initData(WId nativeView, QSize pixelSize)
{
    gs_init_data data = {};
#if defined(__APPLE__)
    data.window.view = (id)reinterpret_cast<void *>(nativeView);
#elif defined(_WIN32)
    data.window.hwnd = reinterpret_cast<void *>(nativeView);
#endif
    data.cx = static_cast<uint32_t>(std::max(1, pixelSize.width()));
    data.cy = static_cast<uint32_t>(std::max(1, pixelSize.height()));
    data.format = GS_BGRA;
    data.zsformat = GS_ZS_NONE;
    return data;
}

// Desenha o quadro do canvas (base) centralizado na janela, mantendo a proporção.
template<typename Render>
void renderLetterboxed(uint32_t windowWidth, uint32_t windowHeight, Render &&render)
{
    obs_video_info video = {};
    if (!obs_get_video_info(&video) || video.base_width == 0 || video.base_height == 0)
        return;

    const float scale = std::min(static_cast<float>(windowWidth) / static_cast<float>(video.base_width),
                                 static_cast<float>(windowHeight) / static_cast<float>(video.base_height));
    const int width = static_cast<int>(static_cast<float>(video.base_width) * scale);
    const int height = static_cast<int>(static_cast<float>(video.base_height) * scale);
    const int x = (static_cast<int>(windowWidth) - width) / 2;
    const int y = (static_cast<int>(windowHeight) - height) / 2;

    gs_viewport_push();
    gs_projection_push();
    gs_ortho(0.0f, static_cast<float>(video.base_width), 0.0f, static_cast<float>(video.base_height), -100.0f,
             100.0f);
    gs_set_viewport(x, y, width, height);
    render();
    gs_projection_pop();
    gs_viewport_pop();
}

} // namespace

ObsDisplays::~ObsDisplays()
{
    destroyAll();
}

DisplayId ObsDisplays::create(WId nativeView, QSize pixelSize, DisplayTarget target, obs_source_t *inputScene)
{
    const gs_init_data data = initData(nativeView, pixelSize);
    OBSDisplay display = obs_display_create(&data, BackgroundColor);
    if (!display)
        return NoDisplay;

    auto entry = std::make_unique<Display>();
    entry->owner = this;
    entry->target = target;
    entry->source = inputScene;
    entry->display = std::move(display);
    obs_display_add_draw_callback(entry->display, draw, entry.get());

    const DisplayId id = m_nextId++;
    m_displays.emplace(id, std::move(entry));
    return id;
}

void ObsDisplays::resize(DisplayId display, QSize pixelSize)
{
    const auto it = m_displays.find(display);
    if (it == m_displays.end())
        return;
    obs_display_resize(it->second->display, static_cast<uint32_t>(std::max(1, pixelSize.width())),
                       static_cast<uint32_t>(std::max(1, pixelSize.height())));
}

void ObsDisplays::destroy(DisplayId display)
{
    const auto it = m_displays.find(display);
    if (it == m_displays.end())
        return;
    // Tira o callback antes de destruir: a thread gráfica não pode ver o ponteiro solto.
    obs_display_remove_draw_callback(it->second->display, draw, it->second.get());
    m_displays.erase(it);
}

void ObsDisplays::setEnabled(DisplayId display, bool enabled)
{
    const auto it = m_displays.find(display);
    if (it != m_displays.end())
        obs_display_set_enabled(it->second->display, enabled);
}

void ObsDisplays::destroyAll()
{
    while (!m_displays.empty())
        destroy(m_displays.begin()->first);
}

void ObsDisplays::setPreview(obs_source_t *scene)
{
    const std::lock_guard lock(m_previewMutex);
    m_preview = scene;
}

void ObsDisplays::draw(void *data, uint32_t width, uint32_t height)
{
    const auto *display = static_cast<const Display *>(data);
    renderLetterboxed(width, height, [display] { display->owner->render(*display); });
}

void ObsDisplays::render(const Display &display) const
{
    switch (display.target.kind) {
    case DisplayTarget::Kind::Program:
        obs_render_main_texture(); // program + overlays + FTB, como sai no telão e na gravação
        return;
    case DisplayTarget::Kind::Preview:
        if (const OBSSource preview = previewSource())
            obs_source_video_render(preview);
        return;
    case DisplayTarget::Kind::Input:
        if (const OBSSource source = inputSource(display))
            obs_source_video_render(source);
        return;
    case DisplayTarget::Kind::Draft:
        if (const OBSSource draft = draftSource())
            obs_source_video_render(draft);
        return;
    }
}

OBSSource ObsDisplays::previewSource() const
{
    const std::lock_guard lock(m_previewMutex);
    return m_preview;
}

// A cena antiga é solta fora do mutex (ver retarget).
void ObsDisplays::setDraft(obs_source_t *scene)
{
    OBSSource previous;
    const std::lock_guard lock(m_previewMutex);
    previous = std::move(m_draft);
    m_draft = scene;
}

OBSSource ObsDisplays::draftSource() const
{
    const std::lock_guard lock(m_previewMutex);
    return m_draft;
}

void ObsDisplays::retarget(const SceneLookup &sceneFor)
{
    // As cenas antigas são soltas fora do mutex: destruir uma fonte pode esperar a thread
    // gráfica, que pode estar esperando este mesmo mutex no render.
    std::vector<OBSSource> released;
    const std::lock_guard lock(m_sourceMutex);
    for (auto &[id, display] : m_displays) {
        if (display->target.kind != DisplayTarget::Kind::Input)
            continue;
        OBSSource current = sceneFor(display->target.input);
        if (current.Get() == display->source.Get())
            continue;
        released.push_back(std::move(display->source));
        display->source = std::move(current);
    }
}

QList<InputId> ObsDisplays::inputTargets() const
{
    QList<InputId> inputs;
    for (const auto &[id, display] : m_displays) {
        if (display->target.kind == DisplayTarget::Kind::Input)
            inputs.append(display->target.input);
    }
    return inputs;
}

OBSSource ObsDisplays::inputSource(const Display &display) const
{
    const std::lock_guard lock(m_sourceMutex);
    return display.source;
}

} // namespace take
