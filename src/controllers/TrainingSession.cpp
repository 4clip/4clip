#include "TrainingSession.h"

#include "Logging.h"
#include "PresetsController.h"
#include "TrainingMode.h"
#include "TrainingProject.h"

#include <utility>

namespace fourclip {

TrainingSession::TrainingSession(Parts parts, QObject *parent)
    : QObject(parent)
    , m_parts(std::move(parts))
{
    Q_ASSERT(m_parts.presets && m_parts.mode && m_parts.snapshot && m_parts.onAir);
}

bool TrainingSession::begin()
{
    if (m_active)
        return true;
    if (m_parts.onAir()) {
        emit refused(tr("Pare a gravação, a transmissão e as saídas externas antes de começar o tour."));
        return false;
    }
    m_previousPath = m_parts.presets->currentPath();
    if (!m_previousPath.isEmpty() && m_parts.presets->autosave())
        m_parts.presets->save();
    m_previous = m_parts.snapshot();
    m_active = true;
    // Antes de abrir: o preset de treino já entra sem webhooks nem saídas.
    m_parts.mode->setActive(true);
    m_parts.presets->reopen(makeTrainingProject(), {});
    qCInfo(lcApp) << "Treino: começou; volta depois para" << m_previousPath;
    return true;
}

bool TrainingSession::end()
{
    if (!m_active)
        return false;
    m_active = false;
    // Ainda em treino ao reabrir: voltar ao preset não é um preset.loaded para os webhooks.
    m_parts.presets->reopen(std::exchange(m_previous, {}), m_previousPath);
    m_parts.mode->setActive(false);
    qCInfo(lcApp) << "Treino: acabou; de volta a" << m_previousPath;
    return !std::exchange(m_previousPath, {}).isEmpty();
}

void TrainingSession::abandon()
{
    if (!m_active)
        return;
    m_active = false;
    m_previous = {};
    m_previousPath.clear();
    m_parts.mode->setActive(false);
}

void TrainingSession::retranslate()
{
    if (m_active && m_parts.rename)
        m_parts.rename(trainingProjectName(), trainingProjectDescription());
}

} // namespace fourclip
