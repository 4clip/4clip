#include "BibleController.h"

namespace take::biblia {

BibleController::BibleController(const Parts &parts, QObject *parent)
    : QObject(parent)
    , m_parts(parts)
{
}

} // namespace take::biblia
