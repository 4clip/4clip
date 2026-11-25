#include "BibleController.h"

namespace fourclip::biblia {

BibleController::BibleController(const Parts &parts, QObject *parent)
    : QObject(parent)
    , m_parts(parts)
{
}

} // namespace fourclip::biblia
