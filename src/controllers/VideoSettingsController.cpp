#include "VideoSettingsController.h"

#include "Engine.h"
#include "ExternalOutputController.h"
#include "ExternalOutputModel.h"
#include "InputModel.h"
#include "Logging.h"
#include "OutputController.h"
#include "VideoFormats.h"

namespace take {

VideoSettingsController::VideoSettingsController(const Services &services, QObject *parent)
    : QObject(parent)
    , m_engine(services.engine)
    , m_inputs(services.inputs)
    , m_output(services.output)
    , m_externalOutputs(services.externalOutputs)
{
    Q_ASSERT(services.engine && services.inputs && services.output);
    // O motor diz qual formato ficou valendo (o pedido, ou o anterior quando recusa).
    connect(services.engine, &Engine::videoFormatChanged, this, &VideoSettingsController::reset);
    watchOutputs();
    m_locked = somethingOnAir();
}

void VideoSettingsController::watchOutputs()
{
    const auto refresh = [this] { refreshLocked(); };
    connect(m_output, &OutputController::recordingChanged, this, refresh);
    connect(m_output, &OutputController::streamingChanged, this, refresh);
    connect(m_output, &OutputController::fullscreenOutputChanged, this, refresh);
    if (!m_externalOutputs)
        return;
    const ExternalOutputModel *model = m_externalOutputs->outputs();
    connect(model, &ExternalOutputModel::dataChanged, this, refresh);
    connect(model, &ExternalOutputModel::modelReset, this, refresh);
    connect(m_externalOutputs, &ExternalOutputController::screenOutputActiveChanged, this, refresh);
}

void VideoSettingsController::reset(const VideoFormat &format)
{
    if (VideoFormats::same(format, m_format))
        return;
    m_format = format;
    emit changed();
}

QVariantMap VideoSettingsController::formatMap() const
{
    return {{QStringLiteral("width"), m_format.width},
            {QStringLiteral("height"), m_format.height},
            {QStringLiteral("fps"), m_format.fps},
            {QStringLiteral("label"), m_format.label()}};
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

// Só pede: m_format muda quando o motor confirma, por videoFormatChanged.
void VideoSettingsController::request(const VideoFormat &format)
{
    if (VideoFormats::same(format, m_format) || !m_engine)
        return;
    if (m_locked) {
        qCWarning(lcApp) << "Formato de vídeo não muda com saída no ar:" << format.label();
        return;
    }
    qCInfo(lcApp) << "Pedido de formato de vídeo:" << format.label();
    m_engine->setVideoFormat(format, m_inputs->inputs());
}

void VideoSettingsController::refreshLocked()
{
    const bool locked = somethingOnAir();
    if (locked == m_locked)
        return;
    m_locked = locked;
    emit lockedChanged();
}

// O que o público vê ou o que fica gravado: trocar o formato faria piscar ou cortar.
bool VideoSettingsController::somethingOnAir() const
{
    if (m_output && (m_output->recording() || m_output->streaming() || m_output->fullscreenOutput()))
        return true;
    return anyExternalOutputActive();
}

bool VideoSettingsController::anyExternalOutputActive() const
{
    if (!m_externalOutputs)
        return false;
    for (const ExternalOutput &output : m_externalOutputs->settings()) {
        if (output.active)
            return true;
    }
    return false;
}

} // namespace take
