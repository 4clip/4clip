#pragma once

#include "Engine.h"

#include <QString>

#include <obs.hpp>

#include <functional>

namespace take {

class ObsProgramEncoders;

// Gravação do program em arquivo (encoders do program + ffmpeg_muxer).
class ObsRecorder
{
public:
    // Estado real da saída. Atenção: pode vir de uma thread da libobs.
    // `error` vem preenchido quando a gravação parou por falha.
    using StateCallback = std::function<void(bool active, const QString &error)>;

    ObsRecorder(ObsProgramEncoders &encoders, StateCallback onState);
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

    ObsProgramEncoders &m_encoders;
    OBSOutputAutoRelease m_output;
    OBSEncoder m_video; // os do program (ObsProgramEncoders), pegos a cada início
    OBSEncoder m_audio;
    StateCallback m_onState;
};

} // namespace take
