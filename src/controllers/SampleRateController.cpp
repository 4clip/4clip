#include "SampleRateController.h"

#include "AudioMixes.h"
#include "Logging.h"

#include <QSettings>

namespace fourclip {

namespace {

const QString SampleRateKey = QStringLiteral("audio/sampleRate");

} // namespace

SampleRateController::SampleRateController(QSettings *settings, int running, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
    , m_running(running)
    , m_chosen(settings ? saved(*settings) : running)
{
}

int SampleRateController::saved(const QSettings &settings)
{
    const int hz = settings.value(SampleRateKey, DefaultAudioSampleRate).toInt();
    return isSupportedSampleRate(hz) ? hz : DefaultAudioSampleRate;
}

void SampleRateController::choose(int hz)
{
    if (!isSupportedSampleRate(hz) || hz == m_chosen)
        return;
    m_chosen = hz;
    if (m_settings)
        m_settings->setValue(SampleRateKey, hz);
    qCInfo(lcApp) << "Taxa de amostragem escolhida:" << hz << "(vale ao reabrir o 4clip)";
    emit chosenChanged();
}

} // namespace fourclip
