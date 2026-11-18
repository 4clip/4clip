#pragma once

#include "Engine.h"

#include <QObject>

#include <obs.hpp>

#include <functional>
#include <memory>
#include <vector>

namespace take {

class ObsProgramEncoders;

// MultiCorder na libobs: para cada input, um obs_view com a cena do input no canal 0 e um
// vídeo próprio (obs_view_add2, no formato do program), um encoder de vídeo ligado a esse vídeo
// e uma saída ffmpeg_muxer. O som é o do program (o AAC do program em ObsProgramEncoders, o
// mesmo da gravação e de todos os arquivos), como no MultiCorder do vMix.
//
// O view segura a cena do input: um input apagado (dropInput) ou outro preset (abort) fecham
// os arquivos na hora, senão o arquivo continuaria gravando uma cena que não existe mais.
//
// Os avisos (callbacks) chegam sempre na thread do Qt: os sinais "stop" das saídas vêm de
// threads da libobs e são reenviados para cá.
class ObsIsoRecorder : public QObject
{
    Q_OBJECT

public:
    struct Callbacks
    {
        std::function<void(bool active)> state;
        std::function<void(InputId input, const QString &reason)> failed;
    };
    // Cena (a de fora, com as camadas) de um input; nullptr se não existe.
    using SceneLookup = std::function<obs_source_t *(InputId)>;

    // Avisos que viram os sinais isoRecording* do motor.
    static Callbacks reportingTo(Engine *engine);

    ObsIsoRecorder(ObsProgramEncoders &encoders, Callbacks callbacks, QObject *parent = nullptr);
    ~ObsIsoRecorder() override;
    ObsIsoRecorder(const ObsIsoRecorder &) = delete;
    ObsIsoRecorder &operator=(const ObsIsoRecorder &) = delete;

    void start(const QList<IsoTarget> &targets, const OutputEncoding &encoding, const SceneLookup &scenes);
    void stop();
    // Fecha só o arquivo de `input` (avisa por failed); o último fechado avisa state(false).
    void dropInput(InputId input);
    // Fecha todos os arquivos na hora, sem esperar o "stop" (avisa state(false)).
    void abort();
    bool active() const { return !m_tracks.empty(); }

private:
    // Um arquivo: a ordem dos membros é a de criação; release() solta na ordem inversa.
    struct Track
    {
        ObsIsoRecorder *owner = nullptr;
        quint64 serial = 0; // identifica o Track no aviso que volta da libobs (o ponteiro pode ser reusado)
        InputId input = NoInput;
        obs_view_t *view = nullptr;
        OBSEncoderAutoRelease video;
        OBSOutputAutoRelease output;
        bool running = false;
    };

    bool startTrack(Track &track, const IsoTarget &target, const OutputEncoding &encoding, obs_source_t *scene,
                    QString *error);
    bool attachVideo(Track &track, const OutputEncoding &encoding, obs_source_t *scene, QString *error);
    bool openOutput(Track &track, const IsoTarget &target, QString *error);
    static void release(Track &track);
    static void close(Track &track);
    static void onStopped(void *data, calldata_t *params);
    void trackStopped(quint64 serial, long long code);
    bool anyRunning() const;
    void finish();

    ObsProgramEncoders &m_encoders;
    Callbacks m_callbacks;
    OBSEncoder m_audio;
    quint64 m_nextSerial = 1;
    std::vector<std::unique_ptr<Track>> m_tracks; // ponteiros estáveis: os sinais recebem o Track
};

} // namespace take
