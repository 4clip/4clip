#pragma once

#include "Transition.h"

#include <QElapsedTimer>
#include <QString>

#include <obs.hpp>

namespace fourclip {

// Um stinger da libobs (obs_stinger_transition do obs-transitions) para um vídeo com um ponto
// de corte fixo, mais a trilha opcional, que é um arquivo à parte tocado junto.
//
// O stinger nunca recebe obs_source_update depois de criado. Cada update recria o ffmpeg_source
// interno na thread de vídeo da libobs (o antigo é liberado lá), e o 4clip lê esse filho na thread
// do Qt (duração e mixagens): com update, o ponteiro poderia ser de uma fonte já liberada. Outro
// ponto de corte é outro ObsStinger (ObsTransitionSet guarda um por vídeo e corte), e a duração
// para o corte em % vem antes, de ObsVideoDurations.
//
// Som: o stinger soma o som do vídeo no som da transição, em cada mixagem que o vídeo tem; o
// vídeo e a trilha só têm a do Master (o som do stinger nunca vai aos buses A–E).
//
// A trilha é um ffmpeg_source, que desenha vídeo se o arquivo tiver (capa de um MP3 ou M4A, ou
// um vídeo escolhido como trilha). Por isso ela entra numa cena privada com o item em escala 0:
// a cena vai ao canal de saída e só o som aparece.
class ObsStinger
{
public:
    enum class State {
        Opening, // abrindo o vídeo
        Ready,
        Failed, // não abriu dentro de OpenTimeoutMs (arquivo corrompido ou formato sem suporte)
    };

    static constexpr int OpenTimeoutMs = 3000;

    ObsStinger(const QString &videoPath, int cutPointMs);
    ~ObsStinger();
    ObsStinger(const ObsStinger &) = delete;
    ObsStinger &operator=(const ObsStinger &) = delete;

    obs_source_t *source() const { return m_transition; }
    // Espera o vídeo abrir e prepara a trilha (vazia: sem trilha).
    State prepare(const QString &audioPath);
    // Trilha para pôr num canal de saída (só som; nullptr sem trilha).
    obs_source_t *track() const { return m_trackScene; }
    // Volta a trilha ao começo (quando a cena dela já está no canal).
    void restartTrack() const;

    static int cutPointMs(const StingerSettings &settings, int videoDurationMs);

private:
    OBSSourceAutoRelease media() const;
    void setTrack(const QString &audioPath);
    static OBSSourceAutoRelease soundOnlyScene(obs_source_t *source);

    OBSSourceAutoRelease m_transition;
    OBSSourceAutoRelease m_track;
    OBSSourceAutoRelease m_trackScene;
    QString m_trackPath;
    QElapsedTimer m_opening;
};

} // namespace fourclip
