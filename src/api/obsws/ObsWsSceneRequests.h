#pragma once

#include "ApiTargets.h"
#include "InputId.h"
#include "ObsWsRequests.h"

#include <QJsonArray>
#include <QJsonObject>

namespace fourclip {

class ApiFunctions;
class InputModel;

// Cenas do OBS = inputs do 4clip. Program e preview são os do switcher; trocar de cena vai pelas
// mesmas funções da API (CutDirect, PreviewInput, QuickPlay), com as mesmas regras.
class ObsWsSceneRequests
{
public:
    ObsWsSceneRequests(ApiFunctions *functions, ApiTargets targets);

    void registerIn(ObsWsRequests &table);

    // [{sceneIndex, sceneName, sceneUuid}] na ordem do OBS: o último é o primeiro input da grade.
    static QJsonArray sceneList(const InputModel &inputs);
    // {<nameKey>: nome, <uuidKey>: uuid}; null nos dois quando não há input.
    static QJsonObject sceneFields(const InputModel &inputs, InputId id, const QString &nameKey, const QString &uuidKey);

private:
    ObsWsResult list() const;
    ObsWsResult current(InputId id, const QString &prefix) const;
    // Executa a função do ApiFunctions com a cena do pedido como input.
    ObsWsResult switchTo(const QString &function, const ObsWsRequestData &data, const ObsWsCall &call);

    ApiFunctions *m_functions = nullptr;
    ApiTargets m_targets;
};

} // namespace fourclip
