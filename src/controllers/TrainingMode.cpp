#include "TrainingMode.h"

#include "Logging.h"

namespace fourclip {

void TrainingMode::setActive(bool on)
{
    if (m_active == on)
        return;
    m_active = on;
    qCInfo(lcApp) << "Modo treino:" << on;
    emit activeChanged(on);
}

QString TrainingMode::refusal()
{
    return tr("Desligado no modo treino");
}

bool TrainingMode::refuses()
{
    if (!m_active)
        return false;
    emit refused(refusal());
    return true;
}

} // namespace fourclip
