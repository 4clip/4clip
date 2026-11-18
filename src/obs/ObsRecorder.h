#pragma once

#include "Engine.h"

#include <QString>

#include <obs.hpp>

#include <functional>
#include <mutex>

namespace take {

class ObsProgramEncoders;

// Gravação do program em arquivo (encoders do program + ffmpeg_muxer). Avisa cada arquivo
// fechado: as partes da gravação dividida ("file_changed" da libobs) e o último, ao parar.
class ObsRecorder
{
public:
    // Estado real da saída. Atenção: pode vir de uma thread da libobs.
    // `error` vem preenchido quando a gravação parou por falha.
    using StateCallback = std::function<void(bool active, const QString &error)>;
    // Arquivo fechado (também de uma thread da libobs).
    using FileCallback = std::function<void(const QString &path)>;

    struct Callbacks
    {
        StateCallback onState;
        // A gravação dividida passou para a parte seguinte. O ffmpeg-mux ainda termina de
        // escrever a anterior por um instante depois deste aviso.
        FileCallback onPartClosed;
        // A gravação parou sem erro; o processo do ffmpeg-mux já saiu.
        FileCallback onLastClosed;
    };

    // Espera antes de avisar uma parte fechada da gravação dividida (o ffmpeg-mux ainda
    // termina de escrever o arquivo anterior depois do "file_changed").
    static constexpr int PartSettleMs = 3000;

    // Avisos que viram os sinais recordingStateChanged, recordingFileClosed e errorOccurred do
    // motor, levados à thread do Qt.
    static Callbacks reportingTo(Engine *engine);

    ObsRecorder(ObsProgramEncoders &encoders, Callbacks callbacks);
    ~ObsRecorder();
    ObsRecorder(const ObsRecorder &) = delete;
    ObsRecorder &operator=(const ObsRecorder &) = delete;

    bool start(const RecordingTarget &target, QString *error);
    void stop();
    bool active() const;

private:
    static void onStarted(void *data, calldata_t *params);
    static void onStopped(void *data, calldata_t *params);
    static void onFileChanged(void *data, calldata_t *params);
    void connectSignals();
    QString takeCurrentFile(const QString &next);

    bool prepareEncoders(const RecordingTarget &target, QString *error);
    void configureMuxer(const RecordingTarget &target);

    ObsProgramEncoders &m_encoders;
    OBSOutputAutoRelease m_output;
    OBSEncoder m_video; // os do program (ObsProgramEncoders), pegos a cada início
    OBSEncoder m_audio;
    Callbacks m_callbacks;
    std::mutex m_fileLock; // o arquivo atual muda na thread da libobs
    QString m_currentFile;
};

} // namespace take
