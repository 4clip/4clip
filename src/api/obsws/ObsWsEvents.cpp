#include "ObsWsEvents.h"

#include "ApiState.h"
#include "AudioModel.h"
#include "InputModel.h"
#include "ObsWsAudioRequests.h"
#include "ObsWsCodes.h"
#include "ObsWsSceneRequests.h"
#include "ObsWsTransitionRequests.h"
#include "OutputController.h"
#include "SwitcherController.h"

#include <utility>

namespace fourclip {

namespace {

const QString OutputActiveKey = QStringLiteral("outputActive");
const QString StartedState = QStringLiteral("OBS_WEBSOCKET_OUTPUT_STARTED");
const QString StoppedState = QStringLiteral("OBS_WEBSOCKET_OUTPUT_STOPPED");

} // namespace

ObsWsEvents::ObsWsEvents(ApiState *state, ApiTargets targets, AudioModel *audio, QObject *parent)
    : QObject(parent)
    , m_targets(targets)
    , m_audio(audio)
    , m_scenes(ObsWsSceneRequests::sceneList(*targets.inputs))
    , m_programId(targets.switcher->programId())
    , m_previewId(targets.switcher->previewId())
    , m_transition(ObsWsTransitionRequests::currentFields(targets.transitions))
    , m_transitionDuration(ObsWsTransitionRequests::currentDuration(targets.transitions))
{
    connect(state, &ApiState::eventOccurred, this, &ObsWsEvents::translate);
    if (audio) {
        connect(audio, &QAbstractItemModel::dataChanged, this,
                [this](const QModelIndex &first, const QModelIndex &last, const QList<int> &roles) {
                    audioChanged(first.row(), last.row(), roles);
                });
    }
}

void ObsWsEvents::translate(const QString &name, const QJsonObject &data)
{
    if (name == QLatin1String("program"))
        scene(QStringLiteral("CurrentProgramSceneChanged"), data, m_programId);
    else if (name == QLatin1String("preview"))
        scene(QStringLiteral("CurrentPreviewSceneChanged"), data, m_previewId);
    else if (name == QLatin1String("inputs"))
        sceneList();
    else if (name == QLatin1String("streaming"))
        output(QStringLiteral("StreamStateChanged"), data);
    else if (name == QLatin1String("recording"))
        recording(data);
    else if (name == QLatin1String("transitions"))
        transitions();
}

// data: {input: {id, number, name} | null}. O ApiState também avisa quando o input no ar só foi
// renomeado ou movido; o OBS não manda este evento nesse caso (a lista nova sai no
// SceneListChanged), então só sai quando o input é outro.
void ObsWsEvents::scene(const QString &type, const QJsonObject &data, InputId &current)
{
    const QJsonValue input = data.value(QStringLiteral("input"));
    const InputId id = input.isObject() ? input.toObject().value(QStringLiteral("id")).toInt() : NoInput;
    if (id == std::exchange(current, id))
        return;
    emit occurred(ObsWs::EventSubscription::Scenes, type,
               ObsWsSceneRequests::sceneFields(*m_targets.inputs, id, QStringLiteral("sceneName"),
                                               QStringLiteral("sceneUuid")));
}

// O "inputs" do ApiState também muda com o tipo do input, que não aparece nas cenas.
void ObsWsEvents::sceneList()
{
    const QJsonArray scenes = ObsWsSceneRequests::sceneList(*m_targets.inputs);
    if (scenes == m_scenes)
        return;
    m_scenes = scenes;
    emit occurred(ObsWs::EventSubscription::Scenes, QStringLiteral("SceneListChanged"),
               {{QStringLiteral("scenes"), scenes}});
}

// data: {active}
void ObsWsEvents::output(const QString &type, const QJsonObject &data)
{
    const bool active = data.value(QStringLiteral("active")).toBool();
    emit occurred(ObsWs::EventSubscription::Outputs, type,
               {{OutputActiveKey, active}, {QStringLiteral("outputState"), active ? StartedState : StoppedState}});
}

void ObsWsEvents::recording(const QJsonObject &data)
{
    const bool active = data.value(QStringLiteral("active")).toBool();
    QJsonObject eventData{{OutputActiveKey, active}, {QStringLiteral("outputState"), active ? StartedState : StoppedState}};
    const QString path = m_targets.output->recordingFile();
    if (!path.isEmpty())
        eventData.insert(QStringLiteral("outputPath"), path);
    emit occurred(ObsWs::EventSubscription::Outputs, QStringLiteral("RecordStateChanged"), eventData);
}

// O "transitions" do ApiState muda com qualquer botão; o OBS só avisa da transição atual (o botão 1).
void ObsWsEvents::transitions()
{
    const QJsonObject current = ObsWsTransitionRequests::currentFields(m_targets.transitions);
    if (current != std::exchange(m_transition, current))
        emit occurred(ObsWs::EventSubscription::Transitions, QStringLiteral("CurrentSceneTransitionChanged"), current);
    // Duração fixa (Cut, Stinger) é null: não há o que avisar.
    const QJsonValue duration = ObsWsTransitionRequests::currentDuration(m_targets.transitions);
    if (duration != std::exchange(m_transitionDuration, duration) && !duration.isNull())
        emit occurred(ObsWs::EventSubscription::Transitions, QStringLiteral("CurrentSceneTransitionDurationChanged"),
                      {{QStringLiteral("transitionDuration"), duration}});
}

void ObsWsEvents::audioChanged(int first, int last, const QList<int> &roles)
{
    const bool muted = roles.isEmpty() || roles.contains(AudioModel::MutedRole);
    const bool volume = roles.isEmpty() || roles.contains(AudioModel::VolumeDbRole);
    for (int row = first; row <= last; ++row) {
        if (muted)
            audioEvent(row, QStringLiteral("InputMuteStateChanged"),
                       {{QStringLiteral("inputMuted"), audioValue(row, AudioModel::MutedRole).toBool()}});
        if (volume)
            audioEvent(row, QStringLiteral("InputVolumeChanged"),
                       ObsWsAudioRequests::volumeFields(audioValue(row, AudioModel::VolumeDbRole).toDouble()));
    }
}

void ObsWsEvents::audioEvent(int row, const QString &type, const QJsonObject &fields)
{
    QJsonObject data = ObsWsAudioRequests::inputFields(m_audio, row);
    if (data.isEmpty())
        return;
    for (auto it = fields.begin(); it != fields.end(); ++it)
        data.insert(it.key(), it.value());
    emit occurred(ObsWs::EventSubscription::Inputs, type, data);
}

QVariant ObsWsEvents::audioValue(int row, int role) const
{
    return m_audio->data(m_audio->index(row), role);
}

} // namespace fourclip
