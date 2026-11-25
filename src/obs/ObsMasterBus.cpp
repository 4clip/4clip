#include "ObsMasterBus.h"

#include "Logging.h"

namespace fourclip {

namespace {

constexpr std::size_t MasterMix = 0;

static_assert(MasterBusFeed::BlockFrames == AUDIO_OUTPUT_FRAMES, "a ponte entrega blocos do tamanho da libobs");

audio_convert_info stereoFloat(int sampleRate)
{
    audio_convert_info conversion{};
    conversion.samples_per_sec = uint32_t(sampleRate);
    conversion.format = AUDIO_FORMAT_FLOAT_PLANAR;
    conversion.speakers = SPEAKERS_STEREO;
    return conversion;
}

} // namespace

ObsMasterBus::ObsMasterBus(int sampleRate)
    : m_feed(sampleRate)
    , m_limiter(sampleRate)
{
    audio_output_info info{};
    info.name = "4clip · Master";
    info.samples_per_sec = uint32_t(sampleRate);
    info.format = AUDIO_FORMAT_FLOAT_PLANAR;
    info.speakers = SPEAKERS_STEREO;
    info.input_callback = &ObsMasterBus::pull;
    info.input_param = this;
    if (audio_output_open(&m_audio, &info) != AUDIO_OUTPUT_SUCCESS) {
        m_audio = nullptr;
        qCWarning(lcEngine) << "Master do 4clip não abriu: a saída usa o áudio da libobs, sem limiter";
        return;
    }
    // Sem allow_clipping a soma chegaria já cortada em ±1 e o limiter não teria o que segurar.
    audio_convert_info conversion = stereoFloat(sampleRate);
    conversion.allow_clipping = true;
    obs_add_raw_audio_callback(MasterMix, &conversion, &ObsMasterBus::push, this);
}

// Primeiro para de receber (ao voltar, a libobs não chama mais push); depois fecha o audio_t,
// que espera a thread dele terminar (ao voltar, pull não é mais chamado).
ObsMasterBus::~ObsMasterBus()
{
    if (!m_audio)
        return;
    obs_remove_raw_audio_callback(MasterMix, &ObsMasterBus::push, this);
    audio_output_close(m_audio);
}

void ObsMasterBus::setSettings(const AudioSettings &settings)
{
    m_limiterOn.store(settings.limiter, std::memory_order_relaxed);
    m_ceilingDb.store(float(settings.limiterCeilingDb), std::memory_order_relaxed);
}

void ObsMasterBus::logProblems()
{
    const std::uint64_t underruns = m_feed.underruns();
    const std::uint64_t dropped = m_feed.dropped();
    if (underruns == m_reportedUnderruns && dropped == m_reportedDropped)
        return;
    qCWarning(lcEngine) << "Master do 4clip: blocos de silêncio" << underruns - m_reportedUnderruns
                        << "e blocos descartados" << dropped - m_reportedDropped << "desde o último aviso";
    m_reportedUnderruns = underruns;
    m_reportedDropped = dropped;
}

// Thread de áudio da libobs.
void ObsMasterBus::push(void *param, std::size_t, audio_data *data)
{
    if (!data)
        return;
    auto *bus = static_cast<ObsMasterBus *>(param);
    bus->m_feed.push(data->timestamp, reinterpret_cast<const float *>(data->data[0]),
                     reinterpret_cast<const float *>(data->data[1]), int(data->frames));
}

// Thread do audio_t do Master do 4clip.
bool ObsMasterBus::pull(void *param, std::uint64_t, std::uint64_t, std::uint64_t *newTs, std::uint32_t,
                        audio_output_data *mixes)
{
    return static_cast<ObsMasterBus *>(param)->produce(newTs, mixes);
}

bool ObsMasterBus::produce(std::uint64_t *newTs, audio_output_data *mixes)
{
    float *left = mixes[MasterMix].data[0];
    float *right = mixes[MasterMix].data[1];
    if (!left || !right || !m_feed.pull(newTs, left, right))
        return false;
    m_limiter.setEnabled(m_limiterOn.load(std::memory_order_relaxed));
    m_limiter.setCeilingDb(double(m_ceilingDb.load(std::memory_order_relaxed)));
    m_limiter.process(left, right, MasterBusFeed::BlockFrames);
    return true;
}

} // namespace fourclip
