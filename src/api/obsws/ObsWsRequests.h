#pragma once

#include "ApiPermissions.h"
#include "ApiTargets.h"
#include "ObsWsRequestData.h"
#include "ObsWsResult.h"

#include <QCoreApplication>
#include <QHash>
#include <QStringList>

#include <functional>
#include <memory>

namespace fourclip {

class ApiFunctions;
class AudioModel;
class ObsWsAudioRequests;
class ObsWsGeneralRequests;
class ObsWsOutputRequests;
class ObsWsSceneRequests;
class ObsWsTransitionRequests;
class PerformanceStats;
struct ApiResult;

// Quem pede, na hora do pedido: as permissões do token agora e os contadores da sessão.
struct ObsWsCall
{
    ApiPermissions granted;
    qint64 incomingMessages = 0;
    qint64 outgoingMessages = 0;
};

// Os pedidos do obs-websocket que o 4clip entende: requestType (com maiúsculas, como no OBS) →
// a permissão do token que ele exige e quem responde. Sem a permissão, 703 CannotAct (o
// protocolo não tem um status de "proibido"); tipo desconhecido, 204. Os pedidos ficam em grupos
// (geral, cenas, transições, saídas, áudio), cada um registrando os seus aqui; um pedido novo é uma entrada
// a mais num grupo. Lista e mapeamento em docs/API.md.
class ObsWsRequests
{
    Q_DECLARE_TR_FUNCTIONS(ObsWsRequests)

public:
    using Handler = std::function<ObsWsResult(const ObsWsRequestData &data, const ObsWsCall &call)>;

    struct Parts
    {
        ApiFunctions *functions = nullptr;
        ApiTargets targets;                // inputs, switcher e output; transitions é opcional
        AudioModel *audio = nullptr;       // opcional: sem ele, nenhuma entrada de áudio
        PerformanceStats *stats = nullptr; // opcional: sem ele, GetStats só traz os da sessão
    };

    explicit ObsWsRequests(Parts parts);
    ~ObsWsRequests();

    void add(const QString &type, ApiPermission permission, Handler handler);
    ObsWsResult run(const QString &type, const QJsonValue &requestData, const ObsWsCall &call) const;
    // Na ordem em que foram registrados.
    const QStringList &names() const { return m_names; }

    // Resultado de uma função do ApiFunctions: falha → 702 com o texto; sem permissão → 703.
    static ObsWsResult fromApi(const ApiResult &result);
    static ObsWsResult forbidden(ApiPermission permission);

private:
    struct Entry
    {
        ApiPermission permission;
        Handler handler;
    };

    QHash<QString, Entry> m_handlers;
    QStringList m_names;
    std::unique_ptr<ObsWsGeneralRequests> m_general;
    std::unique_ptr<ObsWsSceneRequests> m_scenes;
    std::unique_ptr<ObsWsTransitionRequests> m_transitions;
    std::unique_ptr<ObsWsOutputRequests> m_outputs;
    std::unique_ptr<ObsWsAudioRequests> m_audio;
};

} // namespace fourclip
