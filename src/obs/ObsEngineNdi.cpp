// NDI do ObsEngine: o runtime (NdiRuntime) procurado uma vez ao iniciar e as saídas NDI
// (ObsNdiOutputs). A recepção (input NDI) entra aqui no item seguinte do NDI. Fora de
// ObsEngine.cpp para não crescer o motor.
#include "NdiLibraryPaths.h"
#include "ObsEngineParts.h"

#include <utility>

namespace take {

// Nunca falha o motor: sem runtime, a saída NDI só fica indisponível com o motivo.
void ObsEngine::createNdiRuntime(const QStringList &libraries)
{
    const QStringList candidates = libraries.isEmpty() ? NdiLibraryPaths::standard() : libraries;
    m_obs->ndiRuntime = std::make_unique<NdiRuntime>(candidates);
}

// Toda saída NDI leva o Master do Take, qualquer que seja a fonte do vídeo. A cena do preview é
// a do input em preview agora (nullptr sem preview: quadro preto).
void ObsEngine::createNdiOutputs()
{
    ObsNdiOutputs::Context context;
    context.api = m_obs->ndiRuntime ? m_obs->ndiRuntime->api() : nullptr;
    context.master = m_obs->masterBus->audio();
    context.sampleRate = m_obs->runtime.audioSampleRate();
    context.scenes = [this](const DisplayTarget &target) {
        return m_obs->scenes.sceneSource(target.kind == DisplayTarget::Kind::Preview ? m_preview : target.input);
    };
    context.report = [this](int slot, bool active, const QString &error) { reportEngineOutput(slot, active, error); };
    m_obs->ndi = std::make_unique<ObsNdiOutputs>(std::move(context));
}

RuntimeState ObsEngine::ndiRuntime() const
{
    return m_obs->ndiRuntime ? m_obs->ndiRuntime->state() : RuntimeState::Missing;
}

bool ObsEngine::supportsEngineOutput(EngineOutputKind kind) const
{
    return kind == EngineOutputKind::Ndi && ndiRuntime() == RuntimeState::Ready;
}

void ObsEngine::startEngineOutput(int slot, const EngineOutputRequest &request)
{
    if (!supportsEngineOutput(request.kind)) {
        reportEngineOutput(slot, false, QString());
        return;
    }
    m_obs->ndi->start(slot, request);
    refreshShown(); // um input numa saída NDI conta como mostrado
}

void ObsEngine::stopEngineOutput(int slot)
{
    m_obs->ndi->stop(slot);
    refreshShown();
}

// Na fila do Qt, como o SimulatedEngine: o pedido termina antes da confirmação chegar.
void ObsEngine::reportEngineOutput(int slot, bool active, const QString &error)
{
    QMetaObject::invokeMethod(
        this,
        [this, slot, active, error] {
            if (!error.isEmpty())
                emit errorOccurred(error);
            emit engineOutputStateChanged(slot, active);
        },
        Qt::QueuedConnection);
}

} // namespace take
