#include "ObsImageFilters.h"

#include <algorithm>

namespace fourclip {
namespace ObsImageFilters {

namespace {

// Nomes fixos: achar o filtro de novo a cada apply, sem duplicar.
constexpr const char *ColorFilterName = "4clip · cor";
constexpr const char *ChromaFilterName = "4clip · chroma";
constexpr const char *LumaFilterName = "4clip · luma";
constexpr const char *ColorFilterId = "color_filter_v2";
constexpr const char *ChromaFilterId = "chroma_key_filter_v2";
constexpr const char *LumaFilterId = "luma_key_filter_v2";

// O luma_key_filter_v2 trabalha em frações (0 a 1); o domínio, em por cento. Some o que está
// abaixo de luma_min (com a rampa de luma_min_smooth); luma_max no teto não corta o branco.
constexpr double LumaFractionFromPercent = 0.01;
constexpr double LumaKeepsWhite = 1.0;

// O chroma_key_filter_v2 trabalha em milésimos (1 a 1000); o domínio, em por cento.
constexpr int ChromaPerMilleFromPercent = 10;
constexpr int ChromaMinimum = 1;
constexpr uint32_t OpaqueAlpha = 0xFF000000u;

// Contraste e gama no color_filter_v2 (color-correction-filter.c, OBS 33) são ajustes x em
// torno de 0: acima de 0 o fator é x+1, abaixo é 1/(1-x). O domínio usa o próprio fator
// (1 = neutro), então x = f-1 para f >= 1 e x = 1-1/f para f < 1, limitado ao mínimo da
// libobs (-4 no contraste, -3 na gama).
constexpr double ObsContrastMin = -4.0;
constexpr double ObsGammaMin = -3.0;

double obsAdjust(double factor, double minimum)
{
    if (factor >= 1.0)
        return factor - 1.0;
    return std::max(minimum, 1.0 - 1.0 / std::max(factor, 0.01));
}

// A libobs lê a cor como 0xAABBGGRR.
uint32_t obsColor(const QColor &color)
{
    return OpaqueAlpha | uint32_t(color.blue()) << 16 | uint32_t(color.green()) << 8 | uint32_t(color.red());
}

int obsPerMille(int percent)
{
    return std::max(ChromaMinimum, percent * ChromaPerMilleFromPercent);
}

void fillColor(obs_data_t *settings, const ImageAdjust &image)
{
    obs_data_set_double(settings, "brightness", image.brightness);
    obs_data_set_double(settings, "contrast", obsAdjust(image.contrast, ObsContrastMin));
    obs_data_set_double(settings, "saturation", image.saturation - 1.0);
    obs_data_set_double(settings, "hue_shift", image.hue);
    obs_data_set_double(settings, "gamma", obsAdjust(image.gamma, ObsGammaMin));
}

void fillChroma(obs_data_t *settings, const ChromaKey &chroma)
{
    obs_data_set_string(settings, "key_color_type", "custom");
    obs_data_set_int(settings, "key_color", obsColor(chroma.color));
    obs_data_set_int(settings, "similarity", obsPerMille(chroma.tolerance));
    obs_data_set_int(settings, "smoothness", obsPerMille(chroma.smoothness));
}

void fillLuma(obs_data_t *settings, const LumaKey &luma)
{
    obs_data_set_double(settings, "luma_min", luma.threshold * LumaFractionFromPercent);
    obs_data_set_double(settings, "luma_min_smooth", luma.smoothness * LumaFractionFromPercent);
    obs_data_set_double(settings, "luma_max", LumaKeepsWhite);
    obs_data_set_double(settings, "luma_max_smooth", 0.0);
}

// Devolve o filtro com esse nome, criando-o (no fim da cadeia) na primeira vez.
OBSSourceAutoRelease ensureFilter(obs_source_t *content, const char *id, const char *name)
{
    OBSSourceAutoRelease filter = obs_source_get_filter_by_name(content, name);
    if (!filter) {
        filter = obs_source_create_private(id, name, nullptr);
        if (filter)
            obs_source_filter_add(content, filter);
    }
    return filter;
}

// Atualiza o filtro e o liga só quando há efeito a aplicar.
void update(obs_source_t *filter, obs_data_t *settings, bool enabled)
{
    if (!filter)
        return;
    obs_source_update(filter, settings);
    obs_source_set_enabled(filter, enabled);
}

} // namespace

void apply(obs_source_t *content, const ImageAdjust &image)
{
    if (!content)
        return;
    // Ordem fixa na cadeia: chroma e luma recortam a imagem original, antes da correção de cor.
    OBSSourceAutoRelease chroma = ensureFilter(content, ChromaFilterId, ChromaFilterName);
    OBSSourceAutoRelease luma = ensureFilter(content, LumaFilterId, LumaFilterName);
    OBSSourceAutoRelease color = ensureFilter(content, ColorFilterId, ColorFilterName);
    OBSDataAutoRelease chromaSettings = obs_data_create();
    fillChroma(chromaSettings, image.chroma);
    update(chroma, chromaSettings, image.chroma.enabled);

    OBSDataAutoRelease lumaSettings = obs_data_create();
    fillLuma(lumaSettings, image.luma);
    update(luma, lumaSettings, image.luma.enabled);

    OBSDataAutoRelease colorSettings = obs_data_create();
    fillColor(colorSettings, image);
    update(color, colorSettings, !image.isNeutralColor());
}

} // namespace ObsImageFilters
} // namespace fourclip
