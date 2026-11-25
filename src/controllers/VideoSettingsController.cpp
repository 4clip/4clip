#include "VideoSettingsController.h"

#include "Engine.h"
#include "InputModel.h"
#include "Logging.h"
#include "OnAirWatch.h"
#include "VideoFormats.h"

namespace fourclip {

VideoSettingsController::VideoSettingsController(const Services &services, QObject *parent)
    : QObject(parent)
    , m_engine(services.engine)
    , m_inputs(services.inputs)
    , m_onAir(services.onAir)
{
    Q_ASSERT(services.engine && services.inputs && services.onAir);
    // O motor diz o que ficou valendo (o pedido, ou o anterior quando recusa).
    connect(services.engine, &Engine::videoFormatChanged, this, &VideoSettingsController::reset);
    connect(services.engine, &Engine::videoProcessingChanged, this, &VideoSettingsController::resetProcessing);
    connect(m_onAir, &OnAirWatch::videoLockedChanged, this, &VideoSettingsController::lockedChanged);
}

void VideoSettingsController::reset(const VideoFormat &format)
{
    if (VideoFormats::same(format, m_format))
        return;
    m_format = format;
    emit changed();
}

void VideoSettingsController::resetProcessing(const VideoProcessing &processing)
{
    if (processing == m_processing)
        return;
    m_processing = processing;
    emit processingChanged();
}

QVariantMap VideoSettingsController::formatMap() const
{
    QVariantMap map{{QStringLiteral("width"), m_format.width},
                    {QStringLiteral("height"), m_format.height},
                    {QStringLiteral("fps"), m_format.fps},
                    {QStringLiteral("label"), m_format.label()}};
    map.insert(m_format.color.toMap());
    return map;
}

QVariantList VideoSettingsController::resolutions() const
{
    QVariantList list;
    for (const VideoFormats::Resolution &resolution : VideoFormats::resolutions())
        list.append(QVariantMap{{QStringLiteral("width"), resolution.width},
                                {QStringLiteral("height"), resolution.height}});
    return list;
}

QVariantList VideoSettingsController::frameRates() const
{
    QVariantList list;
    for (double fps : VideoFormats::frameRates())
        list.append(fps);
    return list;
}

QVariantMap VideoSettingsController::processingMap() const
{
    return m_processing.toMap();
}

QString VideoSettingsController::gpuName() const
{
    return m_engine ? m_engine->gpuName() : QString();
}

bool VideoSettingsController::locked() const
{
    return m_onAir->videoLocked();
}

void VideoSettingsController::setResolution(int width, int height)
{
    if (!VideoFormats::isResolution(width, height))
        return;
    VideoFormat next = m_format;
    next.width = width;
    next.height = height;
    request(next);
}

void VideoSettingsController::setFrameRate(double fps)
{
    if (!VideoFormats::isFrameRate(fps))
        return;
    VideoFormat next = m_format;
    next.fps = fps;
    request(next);
}

void VideoSettingsController::setColorSpace(const QString &name)
{
    const auto space = VideoColor::spaceFromName(name);
    if (!space)
        return;
    VideoFormat next = m_format;
    next.color.space = *space;
    request(next);
}

void VideoSettingsController::setColorRange(const QString &name)
{
    const auto range = VideoColor::rangeFromName(name);
    if (!range)
        return;
    VideoFormat next = m_format;
    next.color.range = *range;
    request(next);
}

void VideoSettingsController::setScaleQuality(const QString &name)
{
    const auto quality = VideoProcessing::scaleQualityFromName(name);
    if (!quality)
        return;
    VideoProcessing next = m_processing;
    next.scaleQuality = *quality;
    request(next);
}

void VideoSettingsController::setHardwareDecoding(bool on)
{
    VideoProcessing next = m_processing;
    next.hardwareDecoding = on;
    request(next);
}

bool VideoSettingsController::canRequest(const char *what) const
{
    if (!m_engine)
        return false;
    if (locked()) {
        qCWarning(lcApp) << what << "não muda com saída no ar";
        return false;
    }
    return true;
}

// Só pede: m_format muda quando o motor confirma, por videoFormatChanged.
void VideoSettingsController::request(const VideoFormat &format)
{
    if (VideoFormats::same(format, m_format) || !canRequest("Formato de vídeo"))
        return;
    qCInfo(lcApp) << "Pedido de formato de vídeo:" << format.label() << format.color.toMap();
    m_engine->setVideoFormat(format, m_inputs->inputs());
}

// Só pede: m_processing muda quando o motor confirma, por videoProcessingChanged.
void VideoSettingsController::request(const VideoProcessing &processing)
{
    if (processing == m_processing || !canRequest("Processamento de vídeo"))
        return;
    qCInfo(lcApp) << "Pedido de processamento de vídeo:" << processing.toMap();
    m_engine->setVideoProcessing(processing, m_inputs->inputs());
}

} // namespace fourclip
