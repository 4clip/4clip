#pragma once

#include "Engine.h"

#include <QString>

#include <obs.hpp>

#include <functional>

namespace take {

// Gravação do program em arquivo (encoder de vídeo + AAC + ffmpeg_muxer).
class ObsRecorder
{
public:
    // Estado real da saída. Atenção: pode vir de uma thread da libobs.
    // `error` vem preenchido quando a gravação parou por falha.
    using StateCallback = std::function<void(bool active, const QString &error)>;

    explicit ObsRecorder(StateCallback onState);
    ~ObsRecorder();
    ObsRecorder(const ObsRecorder &) = delete;
    ObsRecorder &operator=(const ObsRecorder &) = delete;

    bool start(const RecordingTarget &target, QString *error);
    void stop();
    bool active() const;

private:
    static void onStarted(void *data, calldata_t *params);
    static void onStopped(void *data, calldata_t *params);

    bool prepareEncoders(const RecordingTarget &target, QString *error);
    void configureMuxer(const RecordingTarget &target);
    static QString encoderFor(RecordingTarget::Codec codec);
    static QString firstEncoder(std::initializer_list<const char *> candidates);

    OBSOutputAutoRelease m_output;
    OBSEncoderAutoRelease m_video;
    OBSEncoderAutoRelease m_audio;
    // Encoder de vídeo atual foi criado para este codec e taxa; mudou, cria outro.
    RecordingTarget::Codec m_codec = RecordingTarget::Codec::H264;
    int m_videoKbps = 0;
    StateCallback m_onState;
};

} // namespace take
