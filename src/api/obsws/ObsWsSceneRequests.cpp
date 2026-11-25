#include "ObsWsSceneRequests.h"

#include "ApiFunctions.h"
#include "InputModel.h"
#include "ObsWsNames.h"
#include "SwitcherController.h"

namespace fourclip {

namespace {

const QString SceneNameKey = QStringLiteral("sceneName");
const QString SceneUuidKey = QStringLiteral("sceneUuid");
const QString ProgramPrefix = QStringLiteral("currentProgramScene");
const QString PreviewPrefix = QStringLiteral("currentPreviewScene");

} // namespace

ObsWsSceneRequests::ObsWsSceneRequests(ApiFunctions *functions, ApiTargets targets)
    : m_functions(functions)
    , m_targets(targets)
{
}

void ObsWsSceneRequests::registerIn(ObsWsRequests &table)
{
    table.add(QStringLiteral("GetSceneList"), ApiPermission::Read,
              [this](const ObsWsRequestData &, const ObsWsCall &) { return list(); });
    table.add(QStringLiteral("GetCurrentProgramScene"), ApiPermission::Read, [this](const ObsWsRequestData &, const ObsWsCall &) {
        return current(m_targets.switcher->programId(), ProgramPrefix);
    });
    table.add(QStringLiteral("SetCurrentProgramScene"), ApiPermission::Inputs,
              [this](const ObsWsRequestData &data, const ObsWsCall &call) {
                  return switchTo(QStringLiteral("CutDirect"), data, call);
              });
    table.add(QStringLiteral("GetCurrentPreviewScene"), ApiPermission::Read, [this](const ObsWsRequestData &, const ObsWsCall &) {
        return current(m_targets.switcher->previewId(), PreviewPrefix);
    });
    table.add(QStringLiteral("SetCurrentPreviewScene"), ApiPermission::Inputs,
              [this](const ObsWsRequestData &data, const ObsWsCall &call) {
                  return switchTo(QStringLiteral("PreviewInput"), data, call);
              });
    table.add(QStringLiteral("TriggerStudioModeTransition"), ApiPermission::Inputs,
              [this](const ObsWsRequestData &, const ObsWsCall &call) {
                  return ObsWsRequests::fromApi(m_functions->execute(QStringLiteral("QuickPlay"), {}, call.granted));
              });
}

QJsonArray ObsWsSceneRequests::sceneList(const InputModel &inputs)
{
    const QList<ObsWsNames::Entry> entries = ObsWsNames::scenes(inputs).entries();
    QJsonArray scenes;
    for (qsizetype i = entries.size() - 1; i >= 0; --i) {
        const ObsWsNames::Entry &entry = entries.at(i);
        scenes.append(QJsonObject{
            {QStringLiteral("sceneIndex"), scenes.size()},
            {SceneNameKey, entry.name},
            {SceneUuidKey, entry.uuid},
        });
    }
    return scenes;
}

QJsonObject ObsWsSceneRequests::sceneFields(const InputModel &inputs, InputId id, const QString &nameKey,
                                            const QString &uuidKey)
{
    const ObsWsNames names = ObsWsNames::scenes(inputs);
    const ObsWsNames::Entry *entry = names.at(inputs.rowOf(id));
    if (!entry) // texto vazio, não null: na especificação os campos são String e o OBS sempre tem cena
        return {{nameKey, QString()}, {uuidKey, QString()}};
    return {{nameKey, entry->name}, {uuidKey, entry->uuid}};
}

ObsWsResult ObsWsSceneRequests::list() const
{
    const InputModel &inputs = *m_targets.inputs;
    QJsonObject data = sceneFields(inputs, m_targets.switcher->programId(), ProgramPrefix + QStringLiteral("Name"),
                                   ProgramPrefix + QStringLiteral("Uuid"));
    const QJsonObject preview = sceneFields(inputs, m_targets.switcher->previewId(), PreviewPrefix + QStringLiteral("Name"),
                                            PreviewPrefix + QStringLiteral("Uuid"));
    for (auto it = preview.begin(); it != preview.end(); ++it)
        data.insert(it.key(), it.value());
    data.insert(QStringLiteral("scenes"), sceneList(inputs));
    return ObsWsResult::success(data);
}

// {sceneName, sceneUuid} e os mesmos com o prefixo (currentProgramSceneName...), como no OBS 30.
ObsWsResult ObsWsSceneRequests::current(InputId id, const QString &prefix) const
{
    QJsonObject data = sceneFields(*m_targets.inputs, id, SceneNameKey, SceneUuidKey);
    data.insert(prefix + QStringLiteral("Name"), data.value(SceneNameKey));
    data.insert(prefix + QStringLiteral("Uuid"), data.value(SceneUuidKey));
    return ObsWsResult::success(data);
}

ObsWsResult ObsWsSceneRequests::switchTo(const QString &function, const ObsWsRequestData &data, const ObsWsCall &call)
{
    const ObsWsFound found = data.find(ObsWsNames::scenes(*m_targets.inputs), SceneNameKey, SceneUuidKey);
    if (found.failure)
        return *found.failure;
    // O número da grade: sem ambiguidade com um input que se chame "id:3".
    const ApiParams params{{QStringLiteral("input"), QString::number(found.row + 1)}};
    return ObsWsRequests::fromApi(m_functions->execute(function, params, call.granted));
}

} // namespace fourclip
