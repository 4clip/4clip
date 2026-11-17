#include "ObsImageFilters.h"

namespace take {
namespace ObsImageFilters {

// TODO(aba Imagem): filtros color_filter_v2 e chroma_key_filter_v2 (plugin obs-filters).
void apply(obs_source_t *content, const ImageAdjust &image)
{
    Q_UNUSED(content)
    Q_UNUSED(image)
}

} // namespace ObsImageFilters
} // namespace take
