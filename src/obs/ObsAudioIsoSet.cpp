#include "ObsAudioIsoSet.h"

#include "Logging.h"
#include "ObsAudioIsoFile.h"

#include <obs.h>
#include <util/platform.h>

#include <algorithm>
#include <utility>

namespace fourclip {

namespace {

constexpr int DrainIntervalMs = 100;

} // namespace

ObsAudioIsoSet::ObsAudioIsoSet(FailureReport failed, QObject *parent)
    : QObject(parent)
    , m_failed(std::move(failed))
{
    m_timer.setInterval(DrainIntervalMs);
    connect(&m_timer, &QTimer::timeout, this, &ObsAudioIsoSet::drainAll);
}

// Fechando o 4clip no meio: os arquivos fecham com o cabeçalho certo (o destrutor de cada um
// solta a fonte antes do anel sumir).
ObsAudioIsoSet::~ObsAudioIsoSet()
{
    stop();
}

std::vector<ObsAudioIsoSet::Failure> ObsAudioIsoSet::start(const QList<IsoTarget> &targets, const MediaLookup &media)
{
    std::vector<Failure> failures;
    if (targets.isEmpty())
        return failures;
    obs_audio_info audio{};
    const bool ready = obs_get_audio_info(&audio) && audio.samples_per_sec > 0;
    if (!ready)
        qCWarning(lcOutput) << "ISO (WAV): obs_get_audio_info sem taxa; o áudio da libobs não está pronto";
    const quint64 startNs = os_gettime_ns();
    for (const IsoTarget &target : targets) {
        QString error = tr("o áudio ainda não está pronto; desligue e ligue o MultiCorder de novo");
        std::unique_ptr<ObsAudioIsoFile> file;
        if (ready)
            file = openFile(target, media(target.input), int(audio.samples_per_sec), startNs, &error);
        if (file)
            m_files.push_back(std::move(file));
        else
            failures.push_back({target.input, error});
    }
    if (active())
        m_timer.start();
    return failures;
}

std::unique_ptr<ObsAudioIsoFile> ObsAudioIsoSet::openFile(const IsoTarget &target, obs_source_t *source,
                                                          int sampleRate, quint64 startNs, QString *error)
{
    if (!source) {
        *error = tr("o input não tem som para gravar");
        return nullptr;
    }
    auto file = std::make_unique<ObsAudioIsoFile>(target.input, sampleRate, startNs);
    if (!file->open(target.path)) {
        *error = file->error();
        return nullptr;
    }
    file->attach(source);
    return file;
}

void ObsAudioIsoSet::stop()
{
    m_timer.stop();
    const quint64 now = os_gettime_ns();
    for (const std::unique_ptr<ObsAudioIsoFile> &file : m_files) {
        if (!file->finish(now))
            qCWarning(lcOutput) << "ISO (WAV) do input" << file->input() << "fechou com erro:" << file->error();
    }
    m_files.clear();
}

bool ObsAudioIsoSet::dropInput(InputId input)
{
    const auto found = std::find_if(m_files.begin(), m_files.end(), [input](const auto &file) {
        return file->input() == input;
    });
    if (found == m_files.end())
        return false;
    (*found)->finish(os_gettime_ns());
    m_files.erase(found);
    if (!active())
        m_timer.stop();
    return true;
}

void ObsAudioIsoSet::retarget(InputId input, obs_source_t *source)
{
    for (const std::unique_ptr<ObsAudioIsoFile> &file : m_files) {
        if (file->input() == input)
            file->attach(source);
    }
}

// Os avisos saem depois de a lista estar em ordem: quem recebe pode parar o MultiCorder inteiro.
void ObsAudioIsoSet::drainAll()
{
    const quint64 now = os_gettime_ns();
    std::vector<Failure> failures;
    for (auto it = m_files.begin(); it != m_files.end();) {
        if ((*it)->drain(now)) {
            ++it;
            continue;
        }
        failures.push_back({(*it)->input(), (*it)->error()});
        (*it)->finish(now);
        it = m_files.erase(it);
    }
    if (!active())
        m_timer.stop();
    if (!failures.empty())
        m_failed(failures);
}

} // namespace fourclip
