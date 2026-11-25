#pragma once

#include "Engine.h"

#include <QString>

#include <obs.hpp>

#include <functional>
#include <mutex>

namespace fourclip {

class ObsProgramEncoders;

// Gravação do program em arquivo (encoders do program + ffmpeg_muxer). Avisa cada arquivo
// fechado: as partes da gravação dividida ("file_changed" da libobs) e o último, ao parar.
class ObsRecorder
{
public:
    // Estado real da saída. Atenção: pode vir de uma thread da libobs.
    // `error` vem preenchido quando a gravação parou por falha.
    using StateCallback = std::function<void(bool active, const QString &error)>;
    // Arquivo fechado (também de uma thread da libobs). Pode ser copiado depois de `settleMs`.
    using FileCallback = std::function<void(const QString &path, int settleMs)>;

    struct Callbacks
    {
        StateCallback onState;
        // Uma parte da gravação dividida (no "file_changed", com PartSettleMs: o ffmpeg-mux ainda
        // termina de escrever a anterior por um instante) ou o último arquivo ao parar (sem
        // espera: o processo do ffmpeg-mux já saiu). O último vem também quando a gravação parou
        // com erro, se o arquivo ficou no disco com conteúdo (fragmentado, ainda dá para usar),
        // como no MultiCorder: é quando a cópia na nuvem mais importa.
        FileCallback onFileClosed;
    };

    // Espera antes de copiar uma parte fechada da gravação dividida.
    static constexpr int PartSettleMs = 3000;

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

} // namespace fourclip
