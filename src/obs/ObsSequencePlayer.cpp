#include "ObsSequencePlayer.h"

#include "Logging.h"
#include "ObsLayout.h"

#include <utility>

namespace fourclip {

namespace {

constexpr const char *MediaEndedSignal = "media_ended";

} // namespace

ObsSequencePlayer::ObsSequencePlayer(obs_scene_t *scene, QList<MediaItem> items, Options options,
                                     const VideoFormat &format, PositionCallback onPosition)
    : m_items(std::move(items))
    , m_options(options)
    , m_onPosition(std::move(onPosition))
{
    m_cursor.reset(int(m_items.size()), options.loop, options.shuffle);
    m_imageTimer.setSingleShot(true);
    QObject::connect(&m_imageTimer, &QTimer::timeout, &m_imageTimer, [this] { advanceAutomatically(); });

    addSources(scene, format);
    showCurrent();
}

ObsSequencePlayer::~ObsSequencePlayer()
{
    m_imageTimer.stop();
    if (m_video)
        signal_handler_disconnect(obs_source_get_signal_handler(m_video), MediaEndedSignal, onMediaEnded, this);
}

std::vector<obs_source_t *> ObsSequencePlayer::sources() const
{
    std::vector<obs_source_t *> result;
    for (obs_source_t *source : {m_image.Get(), m_video.Get()}) {
        if (source)
            result.push_back(source);
    }
    return result;
}

obs_source_t *ObsSequencePlayer::currentMediaSource() const
{
    return currentIsMedia() ? m_video.Get() : nullptr;
}

bool ObsSequencePlayer::currentIsMedia() const
{
    const int index = m_cursor.currentItem();
    return index >= 0 && m_items.at(index).type != MediaItem::Type::Image;
}

void ObsSequencePlayer::step(int delta)
{
    if (m_cursor.step(delta))
        showCurrent();
}

void ObsSequencePlayer::onMediaEnded(void *data, calldata_t *)
{
    // Vem da thread de mídia da libobs: o avanço acontece na thread do Qt.
    auto *player = static_cast<ObsSequencePlayer *>(data);
    // Só avança se o item atual é a mídia que terminou (não uma imagem depois dela).
    QMetaObject::invokeMethod(
        &player->m_imageTimer,
        [player] {
            if (player->currentIsMedia())
                player->advanceAutomatically();
        },
        Qt::QueuedConnection);
}

void ObsSequencePlayer::addSources(obs_scene_t *scene, const VideoFormat &format)
{
    m_image = obs_source_create_private("image_source", "4clip · item (imagem)", nullptr);

    OBSDataAutoRelease videoSettings = obs_data_create();
    obs_data_set_bool(videoSettings, "is_local_file", true);
    obs_data_set_bool(videoSettings, "looping", false);
    obs_data_set_bool(videoSettings, "hw_decode", m_options.hardwareDecoding);
    m_video = obs_source_create_private("ffmpeg_source", "4clip · item (vídeo)", videoSettings);
    if (m_video)
        signal_handler_connect(obs_source_get_signal_handler(m_video), MediaEndedSignal, onMediaEnded, this);

    for (auto [source, slot] : {std::pair{m_image.Get(), &m_imageItem}, std::pair{m_video.Get(), &m_videoItem}}) {
        if (!source)
            continue;
        *slot = obs_scene_add(scene, source);
        ObsLayout::fitInto(*slot, format, 0.0f, OBS_BOUNDS_SCALE_INNER);
        obs_sceneitem_set_visible(*slot, false);
    }
}

void ObsSequencePlayer::showCurrent()
{
    const int index = m_cursor.currentItem();
    if (index < 0)
        return;

    const MediaItem &item = m_items.at(index);
    if (item.type == MediaItem::Type::Image)
        showImage(item);
    else
        showMedia(item);

    if (m_onPosition)
        m_onPosition(m_cursor.position(), m_cursor.count());
}

void ObsSequencePlayer::showImage(const MediaItem &item)
{
    if (m_video)
        obs_source_media_stop(m_video);
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_string(settings, "file", item.file.toUtf8().constData());
    obs_source_update(m_image, settings);
    obs_sceneitem_set_visible(m_videoItem, false);
    obs_sceneitem_set_visible(m_imageItem, true);

    m_imageTimer.stop();
    if (m_options.advance == Advance::Automatic)
        m_imageTimer.start(static_cast<int>(item.imageSeconds * 1000.0));
}

void ObsSequencePlayer::showMedia(const MediaItem &item)
{
    m_imageTimer.stop();
    OBSDataAutoRelease settings = obs_data_create();
    obs_data_set_string(settings, "local_file", item.file.toUtf8().constData());
    obs_source_update(m_video, settings);
    obs_sceneitem_set_visible(m_imageItem, false);
    // Áudio também passa aqui: a fonte fica visível, mas não tem imagem (fundo preto).
    obs_sceneitem_set_visible(m_videoItem, true);
    obs_source_media_restart(m_video);
}

void ObsSequencePlayer::advanceAutomatically()
{
    if (m_options.advance != Advance::Automatic)
        return;
    if (m_cursor.step(+1))
        showCurrent();
    else
        qCDebug(lcEngine) << "Fim da lista";
}

} // namespace fourclip
