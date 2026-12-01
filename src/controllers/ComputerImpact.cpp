#include "ComputerImpact.h"

#include "InputModel.h"
#include "PerformanceTestController.h"
#include "RecordingController.h"
#include "StreamingController.h"
#include "VideoSettingsController.h"

#include <cmath>

namespace fourclip {

bool ComputerImpact::State::operator==(const State &other) const
{
    return load.inputs == other.load.inputs && load.cameras == other.load.cameras
           && load.streamDestinations == other.load.streamDestinations && load.isoInputs == other.load.isoInputs
           && hasEstimate == other.hasEstimate && gpuPercent == other.gpuPercent && cpuPercent == other.cpuPercent
           && level == other.level && qFuzzyCompare(1.0 + diskGigabytesPerHour, 1.0 + other.diskGigabytesPerHour);
}

ComputerImpact::ComputerImpact(const Services &services, QObject *parent)
    : QObject(parent)
    , m_test(services.test)
    , m_video(services.video)
    , m_inputs(services.inputs)
    , m_streaming(services.streaming)
    , m_recording(services.recording)
{
    Q_ASSERT(services.test && services.video && services.inputs && services.streaming && services.recording);
    watch();
    m_state = compute();
}

void ComputerImpact::watch()
{
    const auto changed = [this] { refresh(); };
    connect(m_test, &PerformanceTestController::resultsChanged, this, changed);
    connect(m_video, &VideoSettingsController::changed, this, changed);
    connect(m_inputs, &InputModel::countChanged, this, changed);
    connect(m_inputs, &InputModel::modelReset, this, changed);
    connect(m_inputs, &InputModel::dataChanged, this,
            [this](const QModelIndex &, const QModelIndex &, const QList<int> &roles) {
                if (roles.isEmpty() || roles.contains(InputModel::KindRole))
                    refresh();
            }); // um input trocado de tipo
    connect(m_streaming, &StreamingController::changed, this, changed);
    connect(m_recording, &RecordingController::changed, this, changed);
}

void ComputerImpact::refresh()
{
    const State next = compute();
    if (next == m_state)
        return;
    m_state = next;
    emit changed();
}

ComputerImpact::State ComputerImpact::compute() const
{
    State state;
    state.load = projectLoad();
    state.diskGigabytesPerHour = m_recording->totalGigabytesPerHour();
    const auto estimate = ImpactEstimate::estimate(m_test->samples(), m_video->format(), state.load);
    if (!estimate)
        return state;
    state.hasEstimate = true;
    state.gpuPercent = int(std::lround(estimate->gpuPercent));
    state.cpuPercent = int(std::lround(estimate->cpuPercent));
    state.level = ImpactEstimate::key(estimate->level);
    return state;
}

ProjectLoad ComputerImpact::projectLoad() const
{
    ProjectLoad load;
    load.inputs = m_inputs->count();
    for (const Input &input : m_inputs->inputs())
        load.cameras += InputKind::bringsLiveFrames(input.kind) ? 1 : 0;
    load.streamDestinations = m_streaming->enabledCount();
    // O WAV de um input só de áudio não renderiza nem codifica vídeo: não pesa na GPU.
    const QList<InputId> &marked = m_recording->settings().multiCorder.isoInputs;
    load.isoInputs = MultiCorderSettings::pictureCount(marked, m_inputs->inputs());
    return load;
}

} // namespace fourclip
