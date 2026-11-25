#include "OnAirWatch.h"

#include "ExternalOutputController.h"
#include "ExternalOutputModel.h"
#include "MultiCorderController.h"
#include "OutputController.h"

namespace fourclip {

OnAirWatch::OnAirWatch(OutputController *output, ExternalOutputController *externalOutputs, QObject *parent)
    : QObject(parent)
    , m_output(output)
    , m_externalOutputs(externalOutputs)
{
    Q_ASSERT(output);
    watch();
    m_onAir = computeOnAir();
}

void OnAirWatch::watchMultiCorder(MultiCorderController *multiCorder)
{
    m_multiCorder = multiCorder;
    connect(multiCorder, &MultiCorderController::activeChanged, this, &OnAirWatch::refresh);
    refresh();
}

void OnAirWatch::watch()
{
    const auto changed = [this] { refresh(); };
    connect(m_output, &OutputController::recordingChanged, this, changed);
    connect(m_output, &OutputController::streamingChanged, this, changed);
    connect(m_output, &OutputController::fullscreenOutputChanged, this, changed);
    if (!m_externalOutputs)
        return;
    const ExternalOutputModel *model = m_externalOutputs->outputs();
    connect(model, &ExternalOutputModel::dataChanged, this, changed);
    connect(model, &ExternalOutputModel::modelReset, this, changed);
    connect(m_externalOutputs, &ExternalOutputController::screenOutputActiveChanged, this, changed);
}

void OnAirWatch::refresh()
{
    const bool onAir = computeOnAir();
    if (onAir == m_onAir)
        return;
    m_onAir = onAir;
    emit onAirChanged(m_onAir);
    emit videoLockedChanged(m_onAir);
}

bool OnAirWatch::computeOnAir() const
{
    if (m_output && (m_output->recording() || m_output->streaming() || m_output->fullscreenOutput()))
        return true;
    if (m_multiCorder && m_multiCorder->active())
        return true;
    return anyExternalOutputActive();
}

bool OnAirWatch::anyExternalOutputActive() const
{
    if (!m_externalOutputs)
        return false;
    for (const ExternalOutput &output : m_externalOutputs->settings()) {
        if (output.active)
            return true;
    }
    return false;
}

} // namespace fourclip
