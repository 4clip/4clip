#pragma once

#include "ApiTargets.h"
#include "InputId.h"

#include <QHash>
#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QPointer>

namespace fourclip {

class ApiState;
class AudioModel;

// Os eventos do 4clip traduzidos para o obs-websocket. Vêm do ApiState (que já só avisa quando
// muda de fato) e do AudioModel (só mudo e volume: os níveis medidos mudam o tempo todo e o OBS
// os manda por outro evento, de alto volume, que o 4clip não tem).
//
//   program    → CurrentProgramSceneChanged {sceneName, sceneUuid}, se o input é outro (Scenes)
//   preview    → CurrentPreviewSceneChanged {sceneName, sceneUuid}, idem              (Scenes)
//   inputs     → SceneListChanged {scenes}, se a lista de cenas mudou   (Scenes)
//   streaming  → StreamStateChanged {outputActive, outputState}         (Outputs)
//   recording  → RecordStateChanged {outputActive, outputState, outputPath?} (Outputs)
//   transitions → CurrentSceneTransitionChanged {transitionName, transitionUuid}, se o botão 1
//                 é outra transição; CurrentSceneTransitionDurationChanged {transitionDuration},
//                 se a duração dele mudou e não é fixa (Transitions)
//   mudo       → InputMuteStateChanged {inputName, inputUuid, inputMuted}     (Inputs)
//   volume     → InputVolumeChanged {inputName, inputUuid, inputVolumeMul, inputVolumeDb} (Inputs)
class ObsWsEvents : public QObject
{
    Q_OBJECT

public:
    ObsWsEvents(ApiState *state, ApiTargets targets, AudioModel *audio, QObject *parent = nullptr);

signals:
    // `subscription` é o bit de eventSubscriptions (e o eventIntent).
    void occurred(int subscription, const QString &type, const QJsonObject &data);

private:
    void translate(const QString &name, const QJsonObject &data);
    // `current` é o último id avisado deste tipo (program ou preview).
    void scene(const QString &type, const QJsonObject &data, InputId &current);
    void sceneList();
    void output(const QString &type, const QJsonObject &data);
    void recording(const QJsonObject &data);
    void transitions();
    void audioChanged(int first, int last, const QList<int> &roles);
    // {inputName, inputUuid} do canal mais `fields`.
    void audioEvent(int row, const QString &type, const QJsonObject &fields);
    QVariant audioValue(int row, int role) const;

    ApiTargets m_targets;
    QPointer<AudioModel> m_audio;
    QJsonArray m_scenes; // a última lista mandada, para só avisar quando muda
    InputId m_programId = NoInput;
    InputId m_previewId = NoInput;
    QJsonObject m_transition;      // {transitionName, transitionUuid} do botão 1, o último avisado
    QJsonValue m_transitionDuration; // a duração dele, a última avisada
};

} // namespace fourclip
