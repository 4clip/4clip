#pragma once

#include "Engine.h"
#include "MultiCorderSettings.h"

#include <QObject>
#include <QPointer>
#include <QtQml/qqmlregistration.h>

#include <optional>

namespace fourclip {

class RecordingController;
class TrainingMode;

// Replay: com a opção do preset ligada, o motor guarda sempre os últimos segundos do program;
// "Salvar replay" (atalho F9, API) grava esse trecho na pasta das gravações. Liga, desliga e
// religa (duração ou qualidade mudou) seguindo o RecordingSettings do projeto aberto.
class ReplayController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // Confirmado pelo motor: os últimos segundos estão sendo guardados.
    Q_PROPERTY(bool active READ active NOTIFY activeChanged)
    // Memória que o trecho guardado ocupa, pela taxa da gravação do program.
    Q_PROPERTY(int megabytes READ megabytes NOTIFY changed)
    // Faixa da duração guardada (o slider da tela segue o domínio).
    Q_PROPERTY(int minSeconds READ minSeconds CONSTANT)
    Q_PROPERTY(int maxSeconds READ maxSeconds CONSTANT)
    Q_PROPERTY(int stepSeconds READ stepSeconds CONSTANT)

public:
    ReplayController(Engine *engine, RecordingController *recording, QObject *parent = nullptr);

    bool active() const { return m_state == State::Running; }
    // Mixagem de áudio do buffer pedido ao motor (vale enquanto active()).
    int audioMix() const { return m_running.encoding.audioMix; }
    int megabytes() const { return m_megabytes; }
    static int minSeconds() { return MultiCorderSettings::ReplayMinSeconds; }
    static int maxSeconds() { return MultiCorderSettings::ReplayMaxSeconds; }
    static int stepSeconds() { return MultiCorderSettings::ReplayStepSeconds; }

    // Modo treino: o replay fica desligado enquanto ele durar (e volta sozinho depois).
    void setTrainingMode(TrainingMode *training);

    // Recusa (sinal failed) com o replay desligado ou com outro trecho ainda sendo salvo (o
    // nome do próximo arquivo só é livre depois que o anterior existe). O aviso de salvo vem
    // por `saved`.
    Q_INVOKABLE bool save();

signals:
    void activeChanged();
    void changed();
    void failed(const QString &message);
    // Mensagem curta para o operador ("Replay salvo: arquivo.mp4").
    void saved(const QString &message);

private:
    enum class State { Off, Starting, Running, Stopping };
    struct Request
    {
        int seconds = 0;
        OutputEncoding encoding;
        bool operator==(const Request &) const = default;
    };

    Request wanted() const;
    void settingsChanged();
    void sync();
    void startBuffer();
    void stopBuffer();
    void applyState(bool active);
    void reportSaved(const QString &path);
    void reportSaveFailed(const QString &reason);

    QPointer<Engine> m_engine;
    RecordingController *m_recording = nullptr;
    QPointer<TrainingMode> m_training;
    State m_state = State::Off;
    Request m_running;
    // Pedido que o motor recusou: só tenta de novo quando o pedido mudar (ou a opção for
    // desligada e religada), não a cada mudança da gravação.
    std::optional<Request> m_refused;
    bool m_saving = false;
    int m_megabytes = 0;
};

} // namespace fourclip
