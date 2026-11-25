// Transições do ObsEngine: a fonte da libobs de cada TransitionSpec (ObsTransitionSet), a espera
// do vídeo do stinger abrir e a queda para Fade. Fora de ObsEngine.cpp para não crescer o motor.
#include "ObsEngineParts.h"

#include <QFileInfo>

namespace fourclip {

namespace {

// Pré-carga em segundo plano: a libobs abre os vídeos nas threads dela; aqui só se confere, de
// tempos em tempos, quem já abriu (sem travar a interface nem o vídeo).
constexpr int PreloadPollIntervalMs = 50;

} // namespace

void ObsEngine::createTransitions()
{
    // O fim de uma transição chega numa thread da libobs: volta para a thread do Qt.
    m_obs->transitions = std::make_unique<ObsTransitionSet>(
        [this] { QMetaObject::invokeMethod(this, &ObsEngine::finishTransition, Qt::QueuedConnection); });
    m_obs->bus = std::make_unique<ObsProgramBus>(*m_obs->factory, m_format, *m_obs->transitions);
    m_preloadWait.setInterval(PreloadPollIntervalMs);
    connect(&m_preloadWait, &QTimer::timeout, this, &ObsEngine::continuePreload);
}

void ObsEngine::setProgramSource(InputId input)
{
    cancelPendingTransition();
    m_program = input;
    m_obs->bus->setProgram(m_obs->scenes.sceneSource(input));
    applyNdiTally();
}

void ObsEngine::startTransition(const TransitionSpec &spec)
{
    cancelPendingTransition();
    // O destino é sempre o preview: o controlador já decidiu que a transição pode acontecer.
    launchTransition({spec, m_preview});
}

void ObsEngine::preloadStingers(const QList<StingerSettings> &stingers)
{
    m_obs->transitions->preload(stingers);
    continuePreload();
}

void ObsEngine::continuePreload()
{
    if (m_obs->transitions->continuePreload())
        m_preloadWait.start();
    else
        m_preloadWait.stop();
}

void ObsEngine::setTransitionPosition(const TransitionSpec &spec, double position)
{
    cancelPendingTransition();
    m_obs->bus->setManual(spec, position, m_obs->scenes.sceneSource(m_preview));
}

// Stinger novo (ou com outro ponto de corte) leva alguns quadros até o vídeo abrir: a transição
// espera por ele em vez de começar com duração 0 (o que seria um corte seco).
void ObsEngine::launchTransition(const PendingTransition &request)
{
    switch (m_obs->transitions->prepare(request.spec)) {
    case ObsStinger::State::Ready:
        runTransition(request.spec, request.destination);
        return;
    case ObsStinger::State::Opening:
        m_pendingTransition = request;
        m_transitionWait.start();
        return;
    case ObsStinger::State::Failed:
        fallBackToFade(request);
        return;
    }
}

void ObsEngine::retryPendingTransition()
{
    if (!m_pendingTransition) {
        m_transitionWait.stop();
        return;
    }
    const PendingTransition request = *m_pendingTransition;
    cancelPendingTransition();
    launchTransition(request);
}

void ObsEngine::cancelPendingTransition()
{
    m_transitionWait.stop();
    m_pendingTransition.reset();
}

// Nunca tela preta: o vídeo que não abriu vira um Fade com a duração configurada.
void ObsEngine::fallBackToFade(const PendingTransition &request)
{
    const QString file = QFileInfo(request.spec.stinger.videoPath).fileName();
    emit transitionFallback(tr("O vídeo do stinger \"%1\" não abriu. A transição foi feita com Fade.").arg(file));
    runTransition(TransitionSpec::of(TransitionKind::Fade, request.spec.durationMs), request.destination);
}

void ObsEngine::runTransition(const TransitionSpec &spec, InputId destinationInput)
{
    obs_source_t *destination = m_obs->scenes.sceneSource(destinationInput);
    const bool animated = spec.kind != TransitionKind::Cut && spec.durationMs > 0;
    if (animated && m_obs->bus->startAuto(spec, destination)) {
        emit transitionProgress(0.0);
        m_progressTimer.start();
        return;
    }
    m_obs->bus->setProgram(destination);
    finishTransition();
}

void ObsEngine::finishTransition()
{
    m_progressTimer.stop();
    m_obs->transitions->releaseUnwanted(); // o stinger anterior, se o preset não o usa mais
    emit transitionProgress(1.0);
    emit transitionFinished();
}

} // namespace fourclip
