#include "ObsWsRequests.h"

#include "ApiFunctions.h"
#include "ObsWsAudioRequests.h"
#include "ObsWsGeneralRequests.h"
#include "ObsWsOutputRequests.h"
#include "ObsWsSceneRequests.h"
#include "ObsWsTransitionRequests.h"

namespace fourclip {

ObsWsRequests::ObsWsRequests(Parts parts)
    : m_general(std::make_unique<ObsWsGeneralRequests>(this, parts.stats))
    , m_scenes(std::make_unique<ObsWsSceneRequests>(parts.functions, parts.targets))
    , m_transitions(std::make_unique<ObsWsTransitionRequests>(parts.targets.transitions))
    , m_outputs(std::make_unique<ObsWsOutputRequests>(parts.functions, parts.targets.output))
    , m_audio(std::make_unique<ObsWsAudioRequests>(parts.audio))
{
    Q_ASSERT(parts.functions && parts.targets.inputs && parts.targets.switcher && parts.targets.output);
    m_general->registerIn(*this);
    m_scenes->registerIn(*this);
    m_transitions->registerIn(*this);
    m_outputs->registerIn(*this);
    m_audio->registerIn(*this);
}

ObsWsRequests::~ObsWsRequests() = default;

void ObsWsRequests::add(const QString &type, ApiPermission permission, Handler handler)
{
    Q_ASSERT(!m_handlers.contains(type));
    m_handlers.insert(type, {permission, std::move(handler)});
    m_names.append(type);
}

ObsWsResult ObsWsRequests::run(const QString &type, const QJsonValue &requestData, const ObsWsCall &call) const
{
    const auto entry = m_handlers.constFind(type);
    if (entry == m_handlers.cend())
        return ObsWsResult::failure(ObsWs::RequestStatus::UnknownRequestType,
                                    tr("O 4clip não conhece o pedido %1.").arg(type));
    if (!call.granted.testFlag(entry->permission))
        return forbidden(entry->permission);
    return entry->handler(ObsWsRequestData(requestData), call);
}

ObsWsResult ObsWsRequests::fromApi(const ApiResult &result)
{
    if (result.ok)
        return ObsWsResult::success();
    const ObsWs::RequestStatus code
        = result.isForbidden() ? ObsWs::RequestStatus::CannotAct : ObsWs::RequestStatus::RequestProcessingFailed;
    return ObsWsResult::failure(code, result.error);
}

ObsWsResult ObsWsRequests::forbidden(ApiPermission permission)
{
    return ObsWsResult::failure(ObsWs::RequestStatus::CannotAct,
                                tr("Este token não tem a permissão %1.").arg(apiPermissionKey(permission)));
}

} // namespace fourclip
