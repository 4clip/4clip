#include "ObsStingerCache.h"

#include <algorithm>
#include <optional>

namespace fourclip {

namespace {

bool sameStinger(const StingerSettings &a, const StingerSettings &b)
{
    return a.videoPath == b.videoPath && a.cutPointUnit == b.cutPointUnit && a.cutPoint == b.cutPoint;
}

} // namespace

ObsStingerCache::ObsStingerCache(SourceHook onCreated, SourceHook onDestroyed)
    : m_onCreated(std::move(onCreated))
    , m_onDestroyed(std::move(onDestroyed))
{
}

ObsStingerCache::~ObsStingerCache()
{
    for (auto &[key, stinger] : m_stingers)
        m_onDestroyed(stinger->source());
}

// Usar de novo um stinger que a lista não quer mais o devolve ao limite comum (sai por ele).
ObsStinger::State ObsStingerCache::prepare(const StingerSettings &settings)
{
    m_inUse = settings;
    std::erase_if(m_releaseLater, [this, &settings](const StingerKey &key) { return matches(settings, key); });
    return open(settings);
}

std::pair<const ObsStinger *, int> ObsStingerCache::ready(const StingerSettings &settings)
{
    const ObsVideoDurations::Probe video = m_durations.probe(settings.videoPath);
    if (video.state != ObsStinger::State::Ready)
        return {nullptr, 0};
    const auto found = m_stingers.find({settings.videoPath, ObsStinger::cutPointMs(settings, video.durationMs)});
    if (found == m_stingers.end() || !found->second->source())
        return {nullptr, 0};
    return {found->second.get(), video.durationMs};
}

// Arquivo que não abre fica marcado (ObsVideoDurations) até mudar no disco: o próximo aperto cai
// para Fade na hora, sem esperar o vídeo de novo.
ObsStinger::State ObsStingerCache::open(const StingerSettings &settings)
{
    const ObsVideoDurations::Probe video = m_durations.probe(settings.videoPath);
    if (video.state != ObsStinger::State::Ready)
        return video.state;
    const StingerKey key{settings.videoPath, ObsStinger::cutPointMs(settings, video.durationMs)};
    const ObsStinger::State state = stinger(key).prepare(settings.audioPath);
    if (state == ObsStinger::State::Failed) {
        m_durations.markFailed(settings.videoPath);
        dropStinger(key);
    }
    return state;
}

// O mesmo vídeo com o mesmo ponto de corte é um stinger só (a trilha não muda o que abrir).
void ObsStingerCache::preload(const QList<StingerSettings> &stingers)
{
    m_wanted.clear();
    for (const StingerSettings &stinger : stingers) {
        const auto same = [&stinger](const StingerSettings &other) { return sameStinger(stinger, other); };
        if (stinger.hasVideo() && std::none_of(m_wanted.cbegin(), m_wanted.cend(), same)
            && int(m_wanted.size()) < MaxPreloaded)
            m_wanted.push_back(stinger);
    }
    forgetAbandonedOpenings();
    m_opening = m_wanted;
    releaseUnwanted();
}

bool ObsStingerCache::continuePreload()
{
    int opening = 0;
    std::erase_if(m_opening, [this, &opening](const StingerSettings &stinger) {
        if (opening >= MaxParallelOpens)
            return false; // espera a vez: abrir tudo junto estoura o prazo num disco lento
        const bool done = open(stinger) != ObsStinger::State::Opening;
        opening += done ? 0 : 1;
        return done;
    });
    if (m_opening.empty())
        releaseUnwanted(); // agora com as durações: o corte em % já tem o ponto em ms
    return !m_opening.empty();
}

void ObsStingerCache::releaseDeferred()
{
    const std::set<StingerKey> deferred = std::exchange(m_releaseLater, {});
    for (const StingerKey &key : deferred) {
        if (!isWanted(key))
            releaseOrDefer(key);
    }
}

ObsStinger &ObsStingerCache::stinger(const StingerKey &key)
{
    const auto found = m_stingers.find(key);
    if (found != m_stingers.end())
        return *found->second;
    evictIdleStinger();
    auto created = std::make_unique<ObsStinger>(key.first, key.second);
    if (created->source())
        m_onCreated(created->source());
    return *m_stingers.emplace(key, std::move(created)).first->second;
}

void ObsStingerCache::dropStinger(const StingerKey &key)
{
    const auto found = m_stingers.find(key);
    if (found == m_stingers.end())
        return;
    obs_source_t *source = found->second->source();
    if (source && obs_source_active(source))
        return;
    m_onDestroyed(source);
    m_stingers.erase(found);
}

// Sem limite, cada vídeo de stinger usado ficaria aberto. Sai um que não está no ar nem em uso,
// de preferência fora da lista (com as vagas a mais de MaxStingers, sempre há um).
void ObsStingerCache::evictIdleStinger()
{
    if (static_cast<int>(m_stingers.size()) < MaxStingers)
        return;
    std::optional<StingerKey> idle;
    for (const auto &[key, stinger] : m_stingers) {
        if (isBusy(key))
            continue;
        if (!idle || !isWanted(key))
            idle = key; // dropStinger apaga o item de onde `key` vem: copiado
        if (!isWanted(key))
            break;
    }
    if (idle)
        dropStinger(*idle);
}

// Duração ainda desconhecida: o mesmo vídeo basta (o ponto em ms não dá para comparar).
bool ObsStingerCache::matches(const StingerSettings &settings, const StingerKey &key) const
{
    if (settings.videoPath != key.first)
        return false;
    const std::optional<int> durationMs = m_durations.knownDurationMs(key.first);
    return !durationMs || ObsStinger::cutPointMs(settings, *durationMs) == key.second;
}

bool ObsStingerCache::isWanted(const StingerKey &key) const
{
    return std::any_of(m_wanted.cbegin(), m_wanted.cend(),
                       [this, &key](const StingerSettings &stinger) { return matches(stinger, key); });
}

// No ar, ou o da transição em curso ou à espera (que pode estar abrindo: soltar abriria de novo).
bool ObsStingerCache::isBusy(const StingerKey &key) const
{
    if (m_inUse && matches(*m_inUse, key))
        return true;
    const auto found = m_stingers.find(key);
    return found != m_stingers.end() && found->second->source() && obs_source_active(found->second->source());
}

// Uma vez por lista (e quando ela termina de abrir): o que ficou fora dela sai.
void ObsStingerCache::releaseUnwanted()
{
    std::vector<StingerKey> unwanted;
    for (const auto &[key, stinger] : m_stingers) {
        if (!isWanted(key))
            unwanted.push_back(key);
    }
    for (const StingerKey &key : unwanted)
        releaseOrDefer(key);
}

void ObsStingerCache::releaseOrDefer(const StingerKey &key)
{
    if (!m_stingers.contains(key))
        return; // já saiu pelo limite
    if (isBusy(key))
        m_releaseLater.insert(key);
    else
        dropStinger(key);
}

// A duração de um vídeo que a lista nova não usa e ainda abria: fecha o arquivo.
void ObsStingerCache::forgetAbandonedOpenings()
{
    for (const StingerSettings &stinger : m_opening) {
        const auto same = [&stinger](const StingerSettings &other) { return other.videoPath == stinger.videoPath; };
        const bool inUse = m_inUse && m_inUse->videoPath == stinger.videoPath;
        if (!inUse && std::none_of(m_wanted.cbegin(), m_wanted.cend(), same))
            m_durations.forgetOpening(stinger.videoPath);
    }
}

} // namespace fourclip
