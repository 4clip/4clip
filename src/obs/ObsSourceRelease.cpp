#include "ObsSourceRelease.h"

#include "Logging.h"
#include "ObsCameraTypes.h"
#include "ObsSignalProbe.h"

#include <QElapsedTimer>
#include <QThread>

#include <algorithm>

namespace fourclip::ObsSourceRelease {

namespace {

constexpr int ReleasePollMs = 10;

bool allExpired(const std::vector<OBSWeakSourceAutoRelease> &watched)
{
    return std::all_of(watched.cbegin(), watched.cend(),
                       [](const OBSWeakSourceAutoRelease &weak) { return obs_weak_source_expired(weak); });
}

// A destruição em si (fecha a conexão, a porta, a sessão da câmera). Duas vezes: quem soltou a
// última referência noutra thread (áudio) pode enfileirar a destruição logo depois da primeira.
void waitForDestruction()
{
    QElapsedTimer destroying;
    destroying.start();
    obs_wait_for_destroy_queue();
    obs_wait_for_destroy_queue();
    if (destroying.elapsed() > ReleaseTimeoutMs)
        qCWarning(lcEngine) << "Destruir a fonte antiga (stream ou câmera) levou" << destroying.elapsed() << "ms";
}

} // namespace

// Stream com sonda de sinal (ObsStreamSource::create) ou câmera.
bool holdsExclusiveResource(const char *unversionedId, bool hasSignalProbe)
{
    return hasSignalProbe || ObsCameraTypes::isCameraType(unversionedId);
}

std::vector<OBSWeakSourceAutoRelease> watch(const std::vector<obs_source_t *> &sources)
{
    std::vector<OBSWeakSourceAutoRelease> watched;
    for (obs_source_t *source : sources) {
        if (source
            && holdsExclusiveResource(obs_source_get_unversioned_id(source),
                                      ObsSignalProbe::frames(source).has_value()))
            watched.emplace_back(obs_source_get_weak_source(source));
    }
    return watched;
}

void waitUntilReleased(const std::vector<OBSWeakSourceAutoRelease> &watched)
{
    if (watched.empty())
        return;
    QElapsedTimer waiting;
    waiting.start();
    while (!allExpired(watched) && waiting.elapsed() < ReleaseTimeoutMs)
        QThread::msleep(ReleasePollMs);
    waitForDestruction();
    if (!allExpired(watched))
        qCWarning(lcEngine) << "Fonte antiga (stream ou câmera) ainda presa ao abrir a nova";
}

} // namespace fourclip::ObsSourceRelease
