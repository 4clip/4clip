#pragma once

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

    bool start(const QString &filePath, QString *error);
    void stop();
    bool active() const;

private:
    static void onStarted(void *data, calldata_t *params);
    static void onStopped(void *data, calldata_t *params);

    bool prepareEncoders(QString *error);
    static QString firstEncoder(std::initializer_list<const char *> candidates);

    OBSOutputAutoRelease m_output;
    OBSEncoderAutoRelease m_video;
    OBSEncoderAutoRelease m_audio;
    StateCallback m_onState;
};

} // namespace take
