#include "SystemWebhookEvents.h"

#include "Engine.h"
#include "InputModel.h"
#include "PerformanceStats.h"
#include "PresetsController.h"

#include <QSysInfo>

#include <cmath>
#include <utility>

namespace fourclip {

namespace {

const QString PresetKey = QStringLiteral("preset");
const QString PathKey = QStringLiteral("path");

// Uma casa decimal basta para quem lê o aviso.
double rounded(double value)
{
    return std::round(value * 10.0) / 10.0;
}

// O motor libobs não mede a GPU (manda -1): no JSON vira null, não uma porcentagem.
QJsonValue percentOrNull(double percent)
{
    return percent < 0.0 ? QJsonValue(QJsonValue::Null) : QJsonValue(rounded(percent));
}

} // namespace

SystemWebhookEvents::SystemWebhookEvents(Parts parts, QObject *parent)
    : QObject(parent)
    , m_presets(parts.presets)
    , m_stats(parts.stats)
    , m_inputs(parts.inputs)
    , m_projectName(std::move(parts.projectName))
    , m_fourclipVersion(std::move(parts.fourclipVersion))
    , m_benchmarking(std::move(parts.benchmarking))
{
    Q_ASSERT(parts.engine && m_presets && m_stats && m_inputs && m_projectName);
    connect(m_presets, &PresetsController::opened, this, &SystemWebhookEvents::onOpened);
    connect(m_presets, &PresetsController::saved, this, &SystemWebhookEvents::onSaved);
    connect(m_stats, &PerformanceStats::changed, this, &SystemWebhookEvents::onStats);
    connect(parts.engine, &Engine::outputStatsUpdated, this, &SystemWebhookEvents::onOutputStats);
}

void SystemWebhookEvents::announceStartup()
{
    emit occurred(QStringLiteral("app.started"),
        {{QStringLiteral("version"), m_fourclipVersion}, {QStringLiteral("machine"), QSysInfo::machineHostName()}});
}

void SystemWebhookEvents::onOpened(const QString &path)
{
    emit occurred(QStringLiteral("preset.loaded"),
        {{PresetKey, m_projectName()}, {PathKey, path}, {QStringLiteral("inputs"), m_inputs->count()}});
}

void SystemWebhookEvents::onSaved(const QString &path, bool automatic)
{
    emit occurred(QStringLiteral("preset.saved"),
        {{PresetKey, m_projectName()}, {PathKey, path}, {QStringLiteral("autosave"), automatic}});
}

void SystemWebhookEvents::onStats()
{
    const PerformanceSample sample {
        m_stats->fps(), m_stats->renderMs(), m_stats->cpu(), m_stats->gpu(), m_laggedFrames};
    if (m_benchmarking && m_benchmarking()) {
        m_alarm.ignore(sample);
        return;
    }
    if (!m_alarm.add(sample))
        return;
    emit occurred(QStringLiteral("performance.warning"),
        {{QStringLiteral("cpu_percent"), rounded(sample.cpuPercent)},
            {QStringLiteral("gpu_percent"), percentOrNull(sample.gpuPercent)}, {QStringLiteral("fps"), rounded(sample.fps)},
            {QStringLiteral("render_ms"), rounded(sample.renderMs)},
            {QStringLiteral("lagged_frames"), sample.laggedFrames}});
}

void SystemWebhookEvents::onOutputStats(const OutputStats &stats)
{
    m_laggedFrames = stats.laggedFrames;
}

} // namespace fourclip
