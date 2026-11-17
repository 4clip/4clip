#include "ObsAudioFilters.h"

namespace take {
namespace ObsAudioFilters {

namespace {

// Nomes fixos: achar o filtro de novo a cada apply, sem duplicar.
constexpr const char *NoiseGateFilterName = "Take · noise gate";
constexpr const char *CompressorFilterName = "Take · compressor";
constexpr const char *NoiseGateFilterId = "noise_gate_filter";
constexpr const char *CompressorFilterId = "compressor_filter";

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

// Liga ou desliga o filtro com esse nome. Ele é criado (no fim da cadeia, já configurado) na
// primeira vez em que precisa ser ligado; desligado sem existir, nada a fazer.
void setFilterEnabled(obs_source_t *source, const char *id, const char *name, obs_data_t *settings,
                      bool enabled)
{
    OBSSourceAutoRelease filter = obs_source_get_filter_by_name(source, name);
    if (!filter && enabled) {
        filter = obs_source_create_private(id, name, settings);
        if (filter)
            obs_source_filter_add(source, filter);
    }
    if (filter)
        obs_source_set_enabled(filter, enabled);
}

OBSDataAutoRelease noiseGateSettings()
{
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_double(settings, "close_threshold", NoiseGateCloseThresholdDb);
    obs_data_set_double(settings, "open_threshold", NoiseGateOpenThresholdDb);
    return settings;
}

OBSDataAutoRelease compressorSettings()
{
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_double(settings, "ratio", CompressorRatio);
    obs_data_set_double(settings, "threshold", CompressorThresholdDb);
    return settings;
}

void applyTo(obs_source_t *source, const InputAudio &audio, obs_data_t *gate, obs_data_t *compressor)
{
    obs_source_set_volume(source, obs_db_to_mul(float(audio.gainDb)));
    obs_source_set_sync_offset(source, int64_t(audio.delayMs) * NanosecondsPerMillisecond);
    setFilterEnabled(source, NoiseGateFilterId, NoiseGateFilterName, gate, audio.noiseGate);
    setFilterEnabled(source, CompressorFilterId, CompressorFilterName, compressor, audio.compressor);
}

} // namespace

void apply(const std::vector<obs_source_t *> &sources, const InputAudio &audio)
{
    const OBSDataAutoRelease gate = noiseGateSettings();
    const OBSDataAutoRelease compressor = compressorSettings();
    for (obs_source_t *source : sources) {
        if (hasAudio(source))
            applyTo(source, audio, gate, compressor);
    }
}

} // namespace ObsAudioFilters
} // namespace take
