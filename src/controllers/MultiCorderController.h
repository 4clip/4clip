#pragma once

#include "Engine.h"

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QStringList>
#include <QTimer>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class InputModel;
class OutputController;
class RecordingController;
class TrainingMode;

// MultiCorder (ISO, como no vMix): grava cada input marcado em Configurações › Gravação num
// arquivo próprio, sem transições nem overlays. Liga e desliga pelo botão do rodapé, pela API,
// por atalho ou junto com a gravação do program (opção do preset). As marcas e a qualidade
// ficam no RecordingSettings do preset (RecordingController); aqui ficam as regras.
class MultiCorderController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

    // Confirmado pelo motor (algum arquivo ISO gravando).
    Q_PROPERTY(bool active READ active NOTIFY activeChanged)
    Q_PROPERTY(QString time READ time NOTIFY timeChanged)
    // [{id, number, name, detail, marked, audioOnly, gigabytesPerHour}] de todos os inputs, na
    // ordem da grade. audioOnly: o input grava WAV (só o som dele), não MP4/MOV; gigabytesPerHour:
    // o que o arquivo dele ocupa por hora (WAV ou MP4/MOV na qualidade da gravação).
    Q_PROPERTY(QVariantList inputs READ inputs NOTIFY inputsChanged)
    Q_PROPERTY(int markedCount READ markedCount NOTIFY inputsChanged)

public:
    struct Parts
    {
        Engine *engine = nullptr;
        InputModel *inputs = nullptr;
        RecordingController *recording = nullptr;
        OutputController *output = nullptr;
    };

    explicit MultiCorderController(Parts parts, QObject *parent = nullptr);

    bool active() const { return m_active; }
    // Mixagem de áudio pedida ao motor na última partida (vale enquanto active()).
    int audioMix() const { return m_audioMix; }
    QString time() const;
    QVariantList inputs() const;
    int markedCount() const { return int(markedInputs().size()); }

    // Modo treino: o MultiCorder recusa ligar.
    void setTrainingMode(TrainingMode *training);

    Q_INVOKABLE void toggle();
    // Ligado à mão: parar o REC não o desliga. Recusa (sinal failed) sem inputs marcados ou sem
    // pasta para gravar.
    Q_INVOKABLE void start();
    Q_INVOKABLE void stop();
    // Marca ou desmarca um input; ids inexistentes são ignorados.
    Q_INVOKABLE void setMarked(int inputId, bool marked);

signals:
    void activeChanged();
    void timeChanged();
    void inputsChanged();
    void failed(const QString &message);
    // O MultiCorder parou: os arquivos ISO desta partida estão fechados (os que o motor não
    // chegou a criar também vêm; quem usa confere se existem).
    void recorded(const QStringList &paths);

private:
    void watchInputs();
    void inputsEdited(const QList<int> &roles);
    void inputsRemoved();
    void inputsReplaced();
    void recordingSettingsChanged();
    bool pruneMarks();
    void pushAudioOnly();
    QList<InputId> markedInputs() const;
    void begin();
    QList<IsoTarget> targets(const QList<InputId> &marked, QString *error) const;
    void followRecording();
    void applyState(bool active);
    void reportFailure(InputId input, const QString &reason);
    void tick();

    QPointer<Engine> m_engine;
    InputModel *m_inputs = nullptr;
    RecordingController *m_recording = nullptr;
    OutputController *m_output = nullptr;
    QPointer<TrainingMode> m_training;
    QTimer m_clock;
    QList<InputId> m_marks;          // as marcas que a lista mostra (inputsChanged só se mudam)
    double m_isoRate = 0;            // GB/h do MP4/MOV de um input, que a lista mostra
    QHash<InputId, QString> m_names; // nomes dos inputs na partida, para os avisos de falha
    QStringList m_files;             // arquivos da partida, avisados por `recorded` ao parar
    int m_audioMix = AudioMixes::Master;
    bool m_active = false;
    bool m_startedWithRecording = false;
    int m_seconds = 0;
};

} // namespace fourclip
