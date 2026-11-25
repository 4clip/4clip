#include "ObsInputMeters.h"

#include <util/platform.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace fourclip {

namespace {

constexpr float SilenceDb = static_cast<float>(AudioVolume::MinDb);
// Sem áudio chegando (vídeo pausado, no fim ou fora de cena), a fonte não chama o medidor:
// passado este tempo do último callback, o lado conta como silêncio.
constexpr uint64_t StaleNs = 250ULL * 1000000ULL;

float clampDb(float db)
{
    return std::isfinite(db) ? std::max(db, SilenceDb) : SilenceDb;
}

bool hasSound(obs_source_t *source)
{
    return source && (obs_source_get_output_flags(source) & OBS_SOURCE_AUDIO);
}

} // namespace

ObsInputMeters::Tap::Tap(obs_source_t *measured)
    : source(obs_source_get_weak_source(measured))
    , meter(obs_volmeter_create(OBS_FADER_LOG))
    , leftDb(SilenceDb)
    , rightDb(SilenceDb)
{
    obs_volmeter_attach_source(meter, measured);
    obs_volmeter_add_callback(meter, onLevels, this);
}

// O callback sai antes do volmeter (e dos atomics que ele grava): depois de remove_callback a
// thread de áudio não chama mais com este Tap.
ObsInputMeters::Tap::~Tap()
{
    obs_volmeter_remove_callback(meter, onLevels, this);
}

bool ObsInputMeters::Tap::isCurrent(const std::vector<obs_source_t *> &sources) const
{
    if (obs_weak_source_expired(source))
        return false;
    return std::any_of(sources.begin(), sources.end(),
                       [this](obs_source_t *current) { return obs_weak_source_references_source(source, current); });
}

void ObsInputMeters::setInputs(const QList<InputId> &inputs)
{
    m_inputs = inputs;
    for (auto it = m_taps.begin(); it != m_taps.end();) {
        if (m_inputs.contains(it->first))
            ++it;
        else
            it = m_taps.erase(it);
    }
}

QList<InputAudioLevel> ObsInputMeters::poll(const SourcesOf &sourcesOf)
{
    QList<InputAudioLevel> levels;
    for (InputId input : std::as_const(m_inputs)) {
        std::vector<obs_source_t *> sources = sourcesOf(input);
        std::erase_if(sources, [](obs_source_t *source) { return !hasSound(source); });
        Taps &taps = m_taps[input];
        refreshTaps(taps, sources);
        levels.append(levelOf(input, taps));
    }
    return levels;
}

void ObsInputMeters::clear()
{
    m_inputs.clear();
    m_taps.clear();
}

void ObsInputMeters::onLevels(void *data, const float[], const float peak[], const float[])
{
    auto *tap = static_cast<Tap *>(data);
    tap->leftDb = clampDb(peak[0]);
    tap->rightDb = clampDb(peak[1]);
    tap->lastNs = os_gettime_ns();
}

// Solta os medidores de fontes que sumiram ou saíram do input e cria os das fontes novas.
void ObsInputMeters::refreshTaps(Taps &taps, const std::vector<obs_source_t *> &sources)
{
    std::erase_if(taps, [&sources](const std::unique_ptr<Tap> &tap) { return !tap->isCurrent(sources); });
    for (obs_source_t *source : sources) {
        const bool tapped = std::any_of(taps.begin(), taps.end(), [source](const std::unique_ptr<Tap> &tap) {
            return obs_weak_source_references_source(tap->source, source);
        });
        if (!tapped)
            taps.push_back(std::make_unique<Tap>(source));
    }
}

// O input soa o que a fonte mais alta soa, por lado. Fonte mono: a direita repete a esquerda.
InputAudioLevel ObsInputMeters::levelOf(InputId input, const Taps &taps)
{
    InputAudioLevel level;
    level.input = input;
    level.hasAudio = !taps.empty();
    const uint64_t now = os_gettime_ns();
    for (const std::unique_ptr<Tap> &tap : taps) {
        const uint64_t last = tap->lastNs.load();
        if (last == 0 || (now > last && now - last > StaleNs))
            continue;
        const double left = tap->leftDb.load();
        const double right = obs_volmeter_get_nr_channels(tap->meter) == 1 ? left : double(tap->rightDb.load());
        level.leftDb = std::max(level.leftDb, left);
        level.rightDb = std::max(level.rightDb, right);
    }
    return level;
}

} // namespace fourclip
