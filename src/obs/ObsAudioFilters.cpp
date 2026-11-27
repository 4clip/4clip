#include "ObsAudioFilters.h"

#include <array>
#include <cstring>

namespace fourclip {
namespace ObsAudioFilters {

namespace {

// Um filtro da aba Áudio: id do tipo na libobs e nome fixo (achar o filtro de novo a cada apply,
// sem duplicar).
struct FilterKind
{
    const char *id;
    const char *name;
};

// A cadeia, na ordem em que o som passa: o gate corta o ruído antes de o equalizador realçá-lo, e
// o compressor vem por último para segurar o nível já equalizado.
enum ChainPosition : std::size_t { NoiseGate, Equalizer, Compressor, ChainLength };
constexpr std::array<FilterKind, ChainLength> Chain = {{
    {"noise_gate_filter", "4clip · noise gate"},
    {"basic_eq_filter", "4clip · equalizador"},
    {"compressor_filter", "4clip · compressor"},
}};

// Valores fixos desta etapa, os mesmos que a aba mostra ao operador.
constexpr double NoiseGateCloseThresholdDb = -45.0;
constexpr double NoiseGateOpenThresholdDb = -40.0;
constexpr double CompressorRatio = 3.0;
constexpr double CompressorThresholdDb = -18.0;

// obs_source_set_sync_offset trabalha em nanossegundos.
constexpr int64_t NanosecondsPerMillisecond = 1'000'000;

bool hasAudio(obs_source_t *source)
{
    return source && (obs_source_get_output_flags(source) & OBS_SOURCE_AUDIO) != 0;
}

// A libobs põe o filtro novo no índice 0 e passa o som do último índice para o primeiro: quem
// vem depois na cadeia fica num índice menor. O novo vai para depois dos que o seguem.
void placeInChain(obs_source_t *source, obs_source_t *filter, std::size_t position)
{
    std::size_t following = 0;
    for (std::size_t next = position + 1; next < ChainLength; ++next) {
        OBSSourceAutoRelease other = obs_source_get_filter_by_name(source, Chain[next].name);
        if (other)
            ++following;
    }
    obs_source_filter_set_index(source, filter, following);
}

OBSSourceAutoRelease addFilter(obs_source_t *source, std::size_t position, obs_data_t *settings)
{
    OBSSourceAutoRelease filter = obs_source_create_private(Chain[position].id, Chain[position].name, settings);
    if (filter) {
        obs_source_filter_add(source, filter);
        placeInChain(source, filter, position);
    }
    return filter;
}

// Só quando mudou: refazer o filtro com os mesmos valores reiniciaria o estado dele (envelope).
void updateIfChanged(obs_source_t *filter, obs_data_t *settings)
{
    const OBSDataAutoRelease current = obs_source_get_settings(filter);
    if (std::strcmp(obs_data_get_json(current), obs_data_get_json(settings)) != 0)
        obs_source_update(filter, settings);
}

// Liga ou desliga o filtro dessa posição. Ele é criado (já configurado e no lugar certo da cadeia)
// na primeira vez em que precisa ser ligado; desligado sem existir, nada a fazer.
void setFilter(obs_source_t *source, std::size_t position, obs_data_t *settings, bool enabled)
{
    OBSSourceAutoRelease filter = obs_source_get_filter_by_name(source, Chain[position].name);
    if (!filter && !enabled)
        return;
    if (!filter)
        filter = addFilter(source, position, settings);
    else if (enabled)
        updateIfChanged(filter, settings);
    if (filter)
        obs_source_set_enabled(filter, enabled);
}

struct ChainSettings
{
    OBSDataAutoRelease gate = obs_data_create();
    OBSDataAutoRelease equalizer = obs_data_create();
    OBSDataAutoRelease compressor = obs_data_create();
};

void fillSettings(ChainSettings &chain, const InputAudio &audio)
{
    obs_data_set_double(chain.gate, "close_threshold", NoiseGateCloseThresholdDb);
    obs_data_set_double(chain.gate, "open_threshold", NoiseGateOpenThresholdDb);
    obs_data_set_double(chain.equalizer, "low", audio.eqLowDb);
    obs_data_set_double(chain.equalizer, "mid", audio.eqMidDb);
    obs_data_set_double(chain.equalizer, "high", audio.eqHighDb);
    obs_data_set_double(chain.compressor, "ratio", CompressorRatio);
    obs_data_set_double(chain.compressor, "threshold", CompressorThresholdDb);
}

void applyTo(obs_source_t *source, const InputAudio &audio, const ChainSettings &chain)
{
    // Ganho (ajuste de origem) e volume da faixa no mixer, somados.
    obs_source_set_volume(source, obs_db_to_mul(float(audio.gainDb + audio.volumeDb)));
    obs_source_set_sync_offset(source, int64_t(audio.delayMs) * NanosecondsPerMillisecond);
    setFilter(source, NoiseGate, chain.gate, audio.noiseGate);
    setFilter(source, Equalizer, chain.equalizer, audio.equalizer);
    setFilter(source, Compressor, chain.compressor, audio.compressor);
}

} // namespace

void apply(const std::vector<obs_source_t *> &sources, const InputAudio &audio)
{
    ChainSettings chain;
    fillSettings(chain, audio);
    for (obs_source_t *source : sources) {
        if (hasAudio(source))
            applyTo(source, audio, chain);
    }
}

} // namespace ObsAudioFilters
} // namespace fourclip
