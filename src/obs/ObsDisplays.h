#pragma once

#include "Engine.h"

#include <QSize>
#include <QWindow>

#include <obs.hpp>

#include <functional>
#include <map>
#include <memory>
#include <mutex>

namespace fourclip {

// Janelas nativas onde a libobs desenha: program (saída final), preview, um input ou a prévia
// do rascunho do "Adicionar input".
//
// Os desenhos acontecem na thread gráfica da libobs. Por isso as fontes que mudam na thread
// do Qt (o preview e a cena de cada display de input) ficam protegidas por mutex e são lidas
// com referência própria.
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
    // Cena da prévia do rascunho (nullptr: nenhuma), para os displays DisplayTarget::Kind::Draft.
    void setDraft(obs_source_t *scene);
    // As cenas dos inputs foram refeitas (outro projeto, input removido): cada display de input
    // passa a mostrar a cena atual do seu input, ou nada.
    using SceneLookup = std::function<obs_source_t *(InputId input)>;
    void retarget(const SceneLookup &sceneFor);
    // Inputs com display próprio (DisplayTarget::Kind::Input).
    QList<InputId> inputTargets() const;

private:
    struct Display
    {
        ObsDisplays *owner = nullptr;
        DisplayTarget target;
        OBSSource source; // usado só em DisplayTarget::Kind::Input; protegido por m_sourceMutex
        OBSDisplay display;
    };

    static void draw(void *data, uint32_t width, uint32_t height);
    void render(const Display &display) const;
    OBSSource previewSource() const;
    OBSSource draftSource() const;
    OBSSource inputSource(const Display &display) const;

    std::map<DisplayId, std::unique_ptr<Display>> m_displays;
    DisplayId m_nextId = 1;

    mutable std::mutex m_previewMutex;
    OBSSource m_preview;
    OBSSource m_draft; // também protegido por m_previewMutex
    mutable std::mutex m_sourceMutex;
};

} // namespace fourclip
