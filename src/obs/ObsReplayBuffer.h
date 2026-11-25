#pragma once

#include "Engine.h"

#include <QObject>
#include <QTimer>

#include <obs.hpp>

#include <atomic>
#include <functional>

namespace fourclip {

class ObsProgramEncoders;

// Replay na libobs: saída "replay_buffer" (obs-ffmpeg) com os encoders do program (os mesmos da
// gravação, quando a qualidade é a mesma). Guarda max_time_sec na memória; "save"
// (proc_handler) grava o trecho no caminho pedido e o sinal "saved" diz que o arquivo está
// pronto (o caminho vem do proc "get_last_replay"). Um save de cada vez: o nome do arquivo é
// lido das configurações da saída só quando a libobs monta o arquivo.
//
// Os avisos (callbacks) chegam sempre na thread do Qt.
class ObsReplayBuffer : public QObject
{
    Q_OBJECT

public:
    struct Callbacks
    {
        std::function<void(bool active)> state;
        std::function<void(const QString &path)> saved;
        std::function<void(const QString &reason)> failed; // salvar não deu certo
        std::function<void(const QString &message)> error; // não começou ou caiu (para o operador)
    };

    // Avisos que viram os sinais replay* e errorOccurred do motor.
    static Callbacks reportingTo(Engine *engine);

    ObsReplayBuffer(ObsProgramEncoders &encoders, Callbacks callbacks, QObject *parent = nullptr);
    ~ObsReplayBuffer() override;
    ObsReplayBuffer(const ObsReplayBuffer &) = delete;
    ObsReplayBuffer &operator=(const ObsReplayBuffer &) = delete;

    // Não começando, avisa por error e state(false).
    void start(int seconds, const OutputEncoding &encoding);
    void stop();
    void save(const QString &path);
    bool active() const;
    // Roda `work` com o replay parado (o trecho guardado se perde) e religa com a mesma duração e
    // qualidade: a libobs não troca o vídeo (obs_reset_video) com o encoder dele ligado. Se uma
    // parada já tinha sido pedida, não religa: avisa state(false).
    void whileStopped(const std::function<void()> &work);

private:
    bool createOutput(int seconds, const OutputEncoding &encoding, QString *error);
    void connectSignals();
    void disconnectSignals();
    static void onStarted(void *data, calldata_t *params);
    static void onStopped(void *data, calldata_t *params);
    static void onSaved(void *data, calldata_t *params);
    void reportSaved();
    void reportStopped(long long code);
    void abandonSave();
    void post(const std::function<void()> &work);
    void release();

    ObsProgramEncoders &m_encoders;
    Callbacks m_callbacks;
    OBSEncoder m_video;
    OBSEncoder m_audio;
    OBSOutputAutoRelease m_output;
    int m_seconds = 0;
    OutputEncoding m_encoding;
    // Ligado aqui e desligado quando o "stop" chega à thread do Qt. obs_output_active ainda fica
    // true por um instante depois do "stop", e um novo start seria ignorado.
    bool m_running = false;
    bool m_stopping = false; // stop() pedido, "stop" da libobs ainda não chegou
    std::atomic<quint64> m_generation = 0; // muda a cada saída solta
    // Save pendente até o "saved". Sem ele neste prazo (sem quadro novo, pasta sumiu), o
    // operador fica sabendo.
    QTimer m_saveTimeout;
};

} // namespace fourclip
