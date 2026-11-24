#include "BibleController.h"

namespace airo::biblia {

BibleController::BibleController(const Parts &parts, QObject *parent)
    : QObject(parent)
    , m_parts(parts)
{
}

} // namespace airo::biblia
