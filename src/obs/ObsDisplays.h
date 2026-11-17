#pragma once

#include "Engine.h"

#include <QSize>
#include <QWindow>

#include <obs.hpp>

#include <map>
#include <memory>
#include <mutex>

namespace take {

// Janelas nativas onde a libobs desenha: program (saída final), preview ou um input.
//
// Os desenhos acontecem na thread gráfica da libobs. Por isso a fonte de preview,
// que muda na thread do Qt, fica protegida por mutex e é lida com referência própria.
class ObsDisplays
{
public:
    ObsDisplays() = default;
    ~ObsDisplays();
    ObsDisplays(const ObsDisplays &) = delete;
    ObsDisplays &operator=(const ObsDisplays &) = delete;

    DisplayId create(WId nativeView, QSize pixelSize, DisplayTarget target, obs_source_t *inputScene);
    void resize(DisplayId display, QSize pixelSize);
    void destroy(DisplayId display);
    void setEnabled(DisplayId display, bool enabled);
    void destroyAll();

    void setPreview(obs_source_t *scene);

private:
    struct Display
    {
        ObsDisplays *owner = nullptr;
        DisplayTarget target;
        OBSSource source; // usado só em DisplayTarget::Kind::Input
        OBSDisplay display;
    };

    static void draw(void *data, uint32_t width, uint32_t height);
    void render(const Display &display) const;
    OBSSource previewSource() const;

    std::map<DisplayId, std::unique_ptr<Display>> m_displays;
    DisplayId m_nextId = 1;

    mutable std::mutex m_previewMutex;
    OBSSource m_preview;
};

} // namespace take
