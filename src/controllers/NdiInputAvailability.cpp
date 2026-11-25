#include "NdiInputAvailability.h"

#include <QCoreApplication>

namespace fourclip {
namespace NdiInputAvailability {

namespace {

// Q_DECLARE_TR_FUNCTIONS fixa o contexto: o lupdate grava o mesmo que o Text::tr() procura.
struct Text
{
    Q_DECLARE_TR_FUNCTIONS(NdiInputAvailability)
};

} // namespace

QString problem(RuntimeState state)
{
    switch (state) {
    case RuntimeState::Ready: return {};
    case RuntimeState::Missing:
        return Text::tr("O NDI precisa do NDI Tools instalado neste computador. Instale e abra o 4clip de novo.");
    case RuntimeState::Incomplete:
        return Text::tr("A versão do NDI deste computador é antiga demais. Atualize o NDI Tools e abra o 4clip de novo.");
    case RuntimeState::NotInThisEngine: break;
    }
    return Text::tr("O motor de vídeo em uso não recebe NDI.");
}

} // namespace NdiInputAvailability
} // namespace fourclip
