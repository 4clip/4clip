#pragma once

#include "PageInput.h"

#include <QPoint>
#include <QPointF>
#include <QSize>

#include <obs.hpp>

#include <optional>

namespace fourclip {

// Mouse e teclado do operador levados à página (browser_source do obs-browser) de um input
// Navegador ou da prévia do rascunho, como o "Interagir" do OBS. Chamar só na thread do Qt.
namespace ObsPageInput {

// A página da cena de um input e o ponto dela sob o mouse, em pixels da página.
struct Hit
{
    obs_source_t *page = nullptr; // sem posse
    QPoint point;
    bool inside = false; // o ponto cai dentro da página (e não nas faixas em volta)
};

// A página da cena externa de um input (ObsInputScenes: o item do conteúdo, embaixo, e dentro
// dele a fonte de navegador) ou nullptr se ela não tem página.
obs_source_t *pageOf(obs_source_t *inputScene);

// `framePoint` em fração do quadro (`canvas`) até o pixel da página, pelas transformações dos
// itens (aba Posição no item do conteúdo, página de outra proporção inteira no quadro, recorte).
// Vazio: a cena não tem página.
std::optional<Hit> locate(obs_source_t *inputScene, QPointF framePoint, QSize canvas);

void move(const Hit &hit, const PagePointer &pointer);
void leave(obs_source_t *page);
void click(const Hit &hit, const PagePointer &pointer, const PageClick &click);
void wheel(const Hit &hit, const PagePointer &pointer, QPoint delta);
void key(obs_source_t *page, const PageKey &key);
void focus(obs_source_t *page, bool focused);

} // namespace ObsPageInput
} // namespace fourclip
