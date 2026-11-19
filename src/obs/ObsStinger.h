#pragma once

#include "Transition.h"

#include <QByteArray>
#include <QElapsedTimer>
#include <QString>

#include <obs.hpp>

namespace take {

// Um stinger da libobs (obs_stinger_transition do obs-transitions) para um vídeo, mais a trilha
// opcional, que é um arquivo à parte (ffmpeg_source privada) tocado junto.
//
// O ponto de corte vai à libobs sempre em ms ("tp_type" 0). Em % ele depende da duração do
// vídeo, que só se sabe depois que o ffmpeg_source interno do stinger abre o arquivo (numa thread
// da libobs): a duração é lida dele (obs_source_media_get_duration, achado pela árvore do
// stinger) e guardada. Atenção: cada obs_source_update do stinger recria esse ffmpeg_source, a
// libobs só aplica o update no próximo quadro, e começar antes disso (ou antes de o vídeo novo
// abrir) usaria o ponto de corte antigo ou duração 0. Por isso prepare() só devolve Ready
// quando o vídeo já é o novo (outro uuid) e tem duração.
//
// Som: o stinger soma o som do vídeo no som da transição, em cada mixagem que o vídeo tem; o
// vídeo e a trilha só têm a do Master (o som do stinger nunca vai aos buses A–E).
class ObsStinger
{
public:
    enum class State {
        Opening, // abrindo o vídeo ou aplicando o ponto de corte
        Ready,
        Failed, // não abriu dentro de OpenTimeoutMs (arquivo corrompido ou formato sem suporte)
    };

    static constexpr int OpenTimeoutMs = 3000;

    explicit ObsStinger(const QString &videoPath);
    ~ObsStinger();
    ObsStinger(const ObsStinger &) = delete;
    ObsStinger &operator=(const ObsStinger &) = delete;

    obs_source_t *source() const { return m_transition; }
    // Aplica o ponto de corte e a trilha de `settings` (o vídeo é o do construtor).
    State prepare(const StingerSettings &settings);
    // Duração do vídeo, 0 enquanto não abriu.
    int videoDurationMs() const { return m_videoDurationMs; }
    // Trilha para tocar junto (nullptr sem trilha).
    obs_source_t *track() const { return m_track; }

    static int cutPointMs(const StingerSettings &settings, int videoDurationMs);

private:
    obs_source_t *media() const;
    int mediaDurationMs() const;
    bool updatePending() const;
    void keepSoundOnMaster() const;
    void applyCutPoint(int cutPointMs);
    void setTrack(const QString &audioPath);

    QString m_videoPath;
    OBSSourceAutoRelease m_transition;
    OBSSourceAutoRelease m_track;
    QString m_trackPath;
    int m_videoDurationMs = 0;
    int m_appliedCutPointMs = 0;
    QByteArray m_replacedMediaUuid; // vídeo que o último update vai trocar
    QElapsedTimer m_opening; // desde o último update que recriou o vídeo
};

} // namespace take
