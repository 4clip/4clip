#pragma once

#include "MediaItem.h"
#include "Project.h"
#include "SequenceCursor.h"

#include <QList>
#include <QStringList>
#include <QTimer>

#include <atomic>

#include <obs.hpp>

#include <functional>
#include <vector>

namespace fourclip {

// Toca uma sequência de mídia dentro da cena de um input (Lista/Playlist ou Slides).
// A cena ganha uma fonte de imagem parada (ObsFrameSource: lida fora da thread de vídeo, com a
// próxima e a anterior já lidas), uma de vídeo e, se a lista tem GIF, um image_source (que anima
// o GIF); o player troca o arquivo e mostra a fonte certa a cada item. Sem Q_OBJECT de propósito:
// o cabeçalho inclui a libobs.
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
    static void onVideoUpdated(void *data, calldata_t *params);

    // Vídeo do item novo: carregado parado (ao abrir, ou fora do ar e parado) ou tocando.
    enum class Start { Cue, Play };

    void addSources(obs_scene_t *scene, const VideoFormat &format);
    void addItem(obs_scene_t *scene, obs_source_t *source, obs_sceneitem_t **slot, const VideoFormat &format);
    void showCurrent(Start start);
    void showImage(const MediaItem &item);
    void showStill(const MediaItem &item);
    void showAnimated(const MediaItem &item);
    void showMedia(const MediaItem &item, Start start);
    void showOnly(obs_sceneitem_t *item);
    QStringList upcomingStills() const;
    bool onScreen() const;
    Start manualStart() const;
    void advanceAutomatically();
    bool currentIsMedia() const;

    QList<MediaItem> m_items;
    Options m_options;
    PositionCallback m_onPosition;
    SequenceCursor m_cursor;

    obs_source_t *m_scene = nullptr; // a cena do input (sem posse): ativa = no ar
    // Item carregado parado: o update do arquivo é aplicado depois, no tick da libobs, e com o
    // recomeço desligado ("Sempre ligado") ele mesmo dá play. Parado de novo quando chega.
    std::atomic_bool m_cueOnUpdate = false;
    OBSSourceAutoRelease m_still;    // ObsFrameSource
    OBSSourceAutoRelease m_animated; // image_source, só com GIF na lista
    OBSSourceAutoRelease m_video;
    obs_sceneitem_t *m_stillItem = nullptr;
    obs_sceneitem_t *m_animatedItem = nullptr;
    obs_sceneitem_t *m_videoItem = nullptr;
    bool m_shownOnce = false; // a primeira imagem da fonte que acabou de nascer
    // Também é o contexto Qt para trazer o "vídeo terminou" da thread da libobs.
    QTimer m_imageTimer;
};

} // namespace fourclip
