// NDI do ObsEngine: o runtime (NdiRuntime) procurado uma vez ao iniciar. O envio (saídas NDI) e
// a recepção (input NDI) entram aqui nos itens seguintes do NDI. Fora de ObsEngine.cpp para não
// crescer o motor.
#include "NdiLibraryPaths.h"
#include "ObsEngineParts.h"

namespace take {

// Nunca falha o motor: sem runtime, a saída NDI só fica indisponível com o motivo.
void ObsEngine::createNdiRuntime(const QStringList &libraries)
{
    const QStringList candidates = libraries.isEmpty() ? NdiLibraryPaths::standard() : libraries;
    m_obs->ndiRuntime = std::make_unique<NdiRuntime>(candidates);
}

RuntimeState ObsEngine::ndiRuntime() const
{
    return m_obs->ndiRuntime ? m_obs->ndiRuntime->state() : RuntimeState::Missing;
}

} // namespace take
