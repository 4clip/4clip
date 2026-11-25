#pragma once

#include "ImageAdjust.h"

#include <obs.hpp>

namespace fourclip {
namespace ObsImageFilters {

// Aplica a aba Imagem (correção de cor, chroma key) como filtros da libobs na fonte do
// conteúdo do input. Chamar de novo atualiza os filtros existentes, sem recriá-los.
void apply(obs_source_t *content, const ImageAdjust &image);

} // namespace ObsImageFilters
} // namespace fourclip
