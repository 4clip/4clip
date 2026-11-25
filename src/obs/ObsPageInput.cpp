#include "ObsPageInput.h"

#include "ObsBrowserSource.h"

#include <graphics/matrix4.h>
#include <graphics/vec3.h>
#include <obs-interaction.h>

#include <cmath>

namespace fourclip {
namespace ObsPageInput {

namespace {

using ItemFilter = bool (*)(obs_sceneitem_t *item);

// O primeiro item de baixo para cima que passa no filtro.
obs_sceneitem_t *findItem(obs_scene_t *scene, ItemFilter accepts)
{
    struct Search
    {
        ItemFilter accepts;
        obs_sceneitem_t *found = nullptr;
    } search{accepts};
    obs_scene_enum_items(
        scene,
        [](obs_scene_t *, obs_sceneitem_t *item, void *data) {
            auto *state = static_cast<Search *>(data);
            if (!state->accepts(item))
                return true;
            state->found = item;
            return false;
        },
        &search);
    return search.found;
}

bool isPageItem(obs_sceneitem_t *item)
{
    return ObsBrowserSource::isBrowser(obs_sceneitem_get_source(item));
}

// O item do conteúdo é o primeiro da cena externa; as camadas (outros inputs) vêm por cima.
obs_sceneitem_t *contentItem(obs_source_t *inputScene)
{
    obs_scene_t *outer = obs_scene_from_source(inputScene);
    return outer ? findItem(outer, [](obs_sceneitem_t *) { return true; }) : nullptr;
}

obs_sceneitem_t *pageItem(obs_source_t *inputScene)
{
    obs_sceneitem_t *content = contentItem(inputScene);
    obs_scene_t *inner = content ? obs_scene_from_source(obs_sceneitem_get_source(content)) : nullptr;
    return inner ? findItem(inner, isPageItem) : nullptr;
}

// Ponto da cena-mãe no pixel da fonte do item: o inverso do que a libobs usa para desenhá-lo,
// mais o recorte (o desenho começa no primeiro pixel não recortado).
std::optional<vec3> intoItem(obs_sceneitem_t *item, const vec3 &point)
{
    matrix4 draw;
    matrix4 inverse;
    obs_sceneitem_get_draw_transform(item, &draw);
    if (!matrix4_inv(&inverse, &draw))
        return std::nullopt; // item achatado (escala 0)
    vec3 local;
    vec3_transform(&local, &point, &inverse);
    obs_sceneitem_crop crop = {};
    obs_sceneitem_get_crop(item, &crop);
    local.x += static_cast<float>(crop.left);
    local.y += static_cast<float>(crop.top);
    return local;
}

// No macOS o Qt troca os nomes: ControlModifier é a tecla Command e MetaModifier a Control.
uint32_t keyFlags(Qt::KeyboardModifiers keys)
{
    uint32_t flags = INTERACT_NONE;
    if (keys & Qt::ShiftModifier)
        flags |= INTERACT_SHIFT_KEY;
    if (keys & Qt::AltModifier)
        flags |= INTERACT_ALT_KEY;
    if (keys & Qt::KeypadModifier)
        flags |= INTERACT_IS_KEY_PAD;
#ifdef Q_OS_MACOS
    if (keys & Qt::ControlModifier)
        flags |= INTERACT_COMMAND_KEY;
    if (keys & Qt::MetaModifier)
        flags |= INTERACT_CONTROL_KEY;
#else
    if (keys & Qt::ControlModifier)
        flags |= INTERACT_CONTROL_KEY;
#endif
    return flags;
}

uint32_t pointerFlags(const PagePointer &pointer)
{
    uint32_t flags = keyFlags(pointer.keys);
    if (pointer.buttons & Qt::LeftButton)
        flags |= INTERACT_MOUSE_LEFT;
    if (pointer.buttons & Qt::MiddleButton)
        flags |= INTERACT_MOUSE_MIDDLE;
    if (pointer.buttons & Qt::RightButton)
        flags |= INTERACT_MOUSE_RIGHT;
    return flags;
}

obs_mouse_event mouseEvent(const Hit &hit, const PagePointer &pointer)
{
    return {pointerFlags(pointer), hit.point.x(), hit.point.y()};
}

int32_t buttonType(Qt::MouseButton button)
{
    switch (button) {
    case Qt::MiddleButton: return MOUSE_MIDDLE;
    case Qt::RightButton: return MOUSE_RIGHT;
    default: return MOUSE_LEFT;
    }
}

} // namespace

obs_source_t *pageOf(obs_source_t *inputScene)
{
    obs_sceneitem_t *item = inputScene ? pageItem(inputScene) : nullptr;
    return item ? obs_sceneitem_get_source(item) : nullptr;
}

std::optional<Hit> locate(obs_source_t *inputScene, QPointF framePoint, QSize canvas)
{
    obs_sceneitem_t *content = inputScene ? contentItem(inputScene) : nullptr;
    obs_sceneitem_t *page = inputScene ? pageItem(inputScene) : nullptr;
    if (!content || !page)
        return std::nullopt;
    vec3 point;
    vec3_set(&point, static_cast<float>(framePoint.x() * canvas.width()),
             static_cast<float>(framePoint.y() * canvas.height()), 0.0f);
    const std::optional<vec3> inContent = intoItem(content, point);
    const std::optional<vec3> inPage = inContent ? intoItem(page, *inContent) : std::nullopt;
    if (!inPage)
        return std::nullopt;
    obs_source_t *source = obs_sceneitem_get_source(page);
    const QPoint pixel(static_cast<int>(std::floor(inPage->x)), static_cast<int>(std::floor(inPage->y)));
    const bool inside = pixel.x() >= 0 && pixel.y() >= 0 && pixel.x() < static_cast<int>(obs_source_get_width(source))
                        && pixel.y() < static_cast<int>(obs_source_get_height(source));
    return Hit{source, pixel, inside};
}

void move(const Hit &hit, const PagePointer &pointer)
{
    const obs_mouse_event event = mouseEvent(hit, pointer);
    obs_source_send_mouse_move(hit.page, &event, !hit.inside);
}

void leave(obs_source_t *page)
{
    const obs_mouse_event event = {};
    obs_source_send_mouse_move(page, &event, true);
}

void click(const Hit &hit, const PagePointer &pointer, const PageClick &click)
{
    const obs_mouse_event event = mouseEvent(hit, pointer);
    obs_source_send_mouse_click(hit.page, &event, buttonType(click.button), click.released,
                                static_cast<uint32_t>(click.clickCount));
}

void wheel(const Hit &hit, const PagePointer &pointer, QPoint delta)
{
    const obs_mouse_event event = mouseEvent(hit, pointer);
    obs_source_send_mouse_wheel(hit.page, &event, delta.x(), delta.y());
}

// O obs-browser monta o evento do Chromium com `native_vkey` como o código da página
// (event.keyCode), `native_scancode` como o código da tecla no macOS e `native_modifiers` como
// as teclas apertadas; o texto vira o caractere digitado.
void key(obs_source_t *page, const PageKey &key)
{
    QByteArray text = key.text.toUtf8();
    obs_key_event event = {};
    event.modifiers = keyFlags(key.modifiers);
    event.text = text.data();
    event.native_modifiers = event.modifiers;
    event.native_scancode = key.nativeKeyCode;
    event.native_vkey = static_cast<uint32_t>(PageInput::domKeyCode(key.key));
    obs_source_send_key_click(page, &event, key.released);
}

void focus(obs_source_t *page, bool focused)
{
    obs_source_send_focus(page, focused);
}

} // namespace ObsPageInput
} // namespace fourclip
