#include "ObsNdiOutput.h"

#include "NdiSendWorker.h"
#include "NdiSender.h"
#include "ObsNdiAudioFeed.h"
#include "ObsNdiVideoFeed.h"

#include <QCoreApplication>

#include <utility>

namespace fourclip {

std::unique_ptr<ObsNdiOutput> ObsNdiOutput::create(const Context &context, const QString &name, QString *error)
{
    std::unique_ptr<NdiSender> sender = NdiSender::create(context.api, name);
    if (!sender) {
        *error = QCoreApplication::translate("ObsEngine", "o NDI não criou a fonte na rede");
        return nullptr;
    }
    std::unique_ptr<ObsNdiOutput> output(new ObsNdiOutput(std::make_unique<NdiSendWorker>(std::move(sender))));
    output->m_name = name;
    output->m_audio = std::make_unique<ObsNdiAudioFeed>(context.master, context.sampleRate, *output->m_worker);
    output->m_worker->start();
    return output;
}

ObsNdiOutput::ObsNdiOutput(std::unique_ptr<NdiSendWorker> worker)
    : m_worker(std::move(worker))
    , m_video(std::make_unique<ObsNdiVideoFeed>(*m_worker))
{
}

// Os callbacks saem antes da thread: nada chega ao worker depois de parado.
ObsNdiOutput::~ObsNdiOutput()
{
    m_audio.reset();
    m_video.reset();
    m_worker->stop();
}

bool ObsNdiOutput::show(const DisplayTarget &source, obs_source_t *scene, QString *error)
{
    if (keepsVideo(source)) {
        m_source = source;
        m_video->setScene(scene);
        return true;
    }
    m_source = source;
    if (source.kind == DisplayTarget::Kind::Program)
        return m_video->showProgram(error);
    return m_video->showScene(scene, fourCcFor(source.kind), error);
}

// A mesma espécie de fonte já ligada (program → program, preview → preview, input → outro
// input): o vídeo continua; num view, só a cena troca.
bool ObsNdiOutput::keepsVideo(const DisplayTarget &source) const
{
    return m_video->connected() && source.kind == m_source.kind;
}

ndi::VideoFourCc ObsNdiOutput::fourCcFor(DisplayTarget::Kind kind)
{
    return kind == DisplayTarget::Kind::Input ? ndi::FourCcBgra : ndi::FourCcBgrx;
}

void ObsNdiOutput::setScene(obs_source_t *scene)
{
    m_video->setScene(scene);
}

obs_source_t *ObsNdiOutput::scene() const
{
    return m_video->scene();
}

void ObsNdiOutput::suspend()
{
    m_video->disconnect();
}

bool ObsNdiOutput::resume(obs_source_t *scene, QString *error)
{
    if (m_video->connected())
        return true;
    if (m_source.kind == DisplayTarget::Kind::Program)
        return m_video->showProgram(error);
    return m_video->showScene(scene, fourCcFor(m_source.kind), error);
}

QString ObsNdiOutput::networkName() const
{
    const NdiSender *sender = m_worker->sender();
    const QString network = sender ? sender->networkName() : QString();
    return network.isEmpty() ? m_name : network;
}

} // namespace fourclip
