#include "InputAvailability.h"

#include "Engine.h"
#include "InputCatalog.h"
#include "NdiInputAvailability.h"

namespace fourclip::InputAvailability {

QString problem(InputKind::Value kind, const Engine *engine)
{
    if (const QString reason = InputCatalog::info(kind).unavailableReason; !reason.isEmpty())
        return reason;
    if (kind != InputKind::Network)
        return {};
    return NdiInputAvailability::problem(engine ? engine->ndiRuntime() : RuntimeState::NotInThisEngine);
}

} // namespace fourclip::InputAvailability
