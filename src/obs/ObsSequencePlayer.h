#pragma once

#include "MediaItem.h"
#include "Project.h"
#include "SequenceCursor.h"

#include <QList>
#include <QTimer>

#include <obs.hpp>

#include <functional>
#include <vector>

namespace fourclip {

// Toca uma sequência de mídia dentro da cena de um input (Lista/Playlist ou Slides).
// A cena ganha uma fonte de imagem e uma de vídeo; o player troca o arquivo e mostra a
// fonte certa a cada item. Sem Q_OBJECT de propósito: o cabeçalho inclui a libobs.
class ObsSequencePlayer
{
public:
    enum class Advance {
        Automatic, // playlist: vídeo avança ao terminar, imagem depois de imageSeconds
        Manual,    // slides: só o operador avança
    };

    struct Options
    {
        Advance advance = Advance::Automatic;
        bool loop = false;
        bool shuffle = false;
        bool hardwareDecoding = true; // vídeos abrem pela GPU ("hw_decode")
    };

    // Chamado na thread do Qt sempre que o item atual muda.
    using PositionCallback = std::function<void(int index, int count)>;

    ObsSequencePlayer(obs_scene_t *scene, QList<MediaItem> items, Options options, const VideoFormat &format,
                      PositionCallback onPosition);
    ~ObsSequencePlayer();
    ObsSequencePlayer(const ObsSequencePlayer &) = delete;
    ObsSequencePlayer &operator=(const ObsSequencePlayer &) = delete;

    void step(int delta);
    int position() const { return m_cursor.position(); }
    int count() const { return m_cursor.count(); }
    // Fontes do player (para a aba Áudio aplicar ganho e filtros), sem transferir posse.
    std::vector<obs_source_t *> sources() const;
    // A fonte de vídeo/áudio só quando o item atual é vídeo ou áudio; nullptr numa imagem
    // (os controles de mídia não podem agir sobre o vídeo anterior, escondido).
    obs_source_t *currentMediaSource() const;

private:
    static void onMediaEnded(void *data, calldata_t *params);

    void addSources(obs_scene_t *scene, const VideoFormat &format);
    void showCurrent();
    void showImage(const MediaItem &item);
    void showMedia(const MediaItem &item);
    void advanceAutomatically();
    bool currentIsMedia() const;

    QList<MediaItem> m_items;
    Options m_options;
    PositionCallback m_onPosition;
    SequenceCursor m_cursor;

    OBSSourceAutoRelease m_image;
    OBSSourceAutoRelease m_video;
    obs_sceneitem_t *m_imageItem = nullptr;
    obs_sceneitem_t *m_videoItem = nullptr;
    // Também é o contexto Qt para trazer o "vídeo terminou" da thread da libobs.
    QTimer m_imageTimer;
};

} // namespace fourclip
