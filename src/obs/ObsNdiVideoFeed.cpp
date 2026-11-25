#include "ObsNdiVideoFeed.h"

#include "Logging.h"
#include "NdiFrames.h"
#include "NdiSendWorker.h"
#include "ObsRawVideoOutput.h"

#include <QCoreApplication>

namespace fourclip {

namespace {

constexpr uint32_t SceneChannel = 0;
constexpr uint32_t HdMinHeight = 720; // daqui para cima o NDI espera BT.709; abaixo, BT.601

NdiVideoFormat formatOf(const obs_video_info &ovi, ndi::VideoFourCc fourCc)
{
    NdiVideoFormat format;
    format.width = int(ovi.output_width);
    format.height = int(ovi.output_height);
    format.fourCc = fourCc;
    format.frameRateN = int(ovi.fps_num);
    format.frameRateD = int(ovi.fps_den);
    return format;
}

bool currentVideo(obs_video_info *ovi, QString *error)
{
    if (obs_get_video_info(ovi))
        return true;
    qCWarning(lcEngine) << "NDI: obs_get_video_info falhou (vídeo da libobs não iniciado)";
    *error = QCoreApplication::translate("ObsEngine", "o vídeo ainda não está pronto; desligue e ligue a saída de novo");
    return false;
}

} // namespace

ObsNdiVideoFeed::ObsNdiVideoFeed(NdiSendWorker &worker)
    : m_worker(worker)
{
}

ObsNdiVideoFeed::~ObsNdiVideoFeed()
{
    disconnect();
}

bool ObsNdiVideoFeed::showProgram(QString *error)
{
    disconnect();
    obs_video_info ovi{};
    if (!currentVideo(&ovi, error))
        return false;
    video_scale_info conversion{};
    conversion.format = VIDEO_FORMAT_UYVY;
    conversion.width = ovi.output_width;
    conversion.height = ovi.output_height;
    conversion.range = VIDEO_RANGE_PARTIAL;
    conversion.colorspace = ovi.output_height >= HdMinHeight ? VIDEO_CS_709 : VIDEO_CS_601;
    return connectTo(obs_get_video(), &conversion, formatOf(ovi, ndi::FourCcUyvy), error);
}

bool ObsNdiVideoFeed::showScene(obs_source_t *scene, ndi::VideoFourCc fourCc, QString *error)
{
    disconnect();
    obs_video_info ovi{};
    if (!currentVideo(&ovi, error))
        return false;
    video_t *video = nullptr;
    if (!createView(scene, ovi, &video, error))
        return false;
    if (connectTo(video, nullptr, formatOf(ovi, fourCc), error))
        return true;
    releaseView();
    return false;
}

// O vídeo do view: o mesmo formato do program, em BGRA (a libobs copia a textura direto, com
// alfa; sem conversão de GPU, que só existe para os formatos YUV).
bool ObsNdiVideoFeed::createView(obs_source_t *scene, const obs_video_info &base, video_t **video, QString *error)
{
    obs_video_info ovi = base;
    ovi.output_format = VIDEO_FORMAT_BGRA;
    ovi.gpu_conversion = false;
    m_view = obs_view_create();
    setScene(scene);
    *video = obs_view_add2(m_view, &ovi);
    if (*video)
        return true;
    releaseView();
    *error = QCoreApplication::translate("ObsEngine", "não foi possível criar o vídeo da saída");
    return false;
}

bool ObsNdiVideoFeed::connectTo(video_t *video, const video_scale_info *conversion, const NdiVideoFormat &format,
                                QString *error)
{
    m_worker.configureVideo(format); // nenhum quadro chegando aqui: seguro realocar
    m_width = format.width;
    m_height = format.height;
    m_raw = ObsRawVideoOutput::start(video, conversion, &ObsNdiVideoFeed::receive, this, error);
    return m_raw != nullptr;
}

void ObsNdiVideoFeed::setScene(obs_source_t *scene)
{
    if (!m_view || scene == m_scene)
        return;
    obs_view_set_source(m_view, SceneChannel, scene);
    m_scene = scene;
}

// Depois de soltar a saída crua a libobs não chama mais receive. O view sai depois
// (obs_view_remove tira o vídeo do laço de render), como no MultiCorder.
void ObsNdiVideoFeed::disconnect()
{
    m_raw.reset();
    releaseView();
}

void ObsNdiVideoFeed::releaseView()
{
    if (!m_view)
        return;
    obs_view_set_source(m_view, SceneChannel, nullptr);
    obs_view_remove(m_view);
    obs_view_destroy(m_view);
    m_view = nullptr;
    m_scene = nullptr;
}

// Thread de vídeo da libobs: sem trava longa, sem alocar, sem Qt.
void ObsNdiVideoFeed::receive(void *param, video_data *frame)
{
    if (!frame || !frame->data[0])
        return;
    auto *feed = static_cast<ObsNdiVideoFeed *>(param);
    NdiVideoPicture picture;
    picture.data = frame->data[0];
    picture.lineBytes = int(frame->linesize[0]);
    picture.width = feed->m_width;
    picture.height = feed->m_height;
    picture.timestampNs = std::int64_t(frame->timestamp);
    feed->m_worker.pushVideo(picture);
}

} // namespace fourclip
