// API do AppController (Configurações › API e WebSocket): servidores, anúncio mDNS, snapshots e
// o nome do preset no state. Fora de AppController.cpp para a raiz de composição não crescer.
#include "AppController.h"

#include "ApiController.h"
#include "ApiState.h"
#include "AudioModel.h"
#include "AudioRouting.h"
#include "AudioSettingsController.h"
#include "ComputerName.h"
#include "ServiceAnnouncer.h"

#include <QCoreApplication>

namespace fourclip {

// Liga os servidores que estavam ligados. Anúncio Bonjour só no macOS (nas outras plataformas,
// a porta nula); snapshots pelas miniaturas da grade.
void AppController::createApi()
{
    ApiController::Parts parts{m_settings,
                               m_secrets.get(),
                               {m_inputs, m_switcher, m_overlays, m_output, m_media, m_multiCorder, m_replay,
                                {m_audio, m_audioRouting, m_audioSettings}, m_transitions, m_plugins, m_browser},
                               m_audio,
                               m_stats};
    parts.announcer = makeSystemServiceAnnouncer();
    parts.computerName = computerName();
    parts.fourclipVersion = QCoreApplication::applicationVersion();
    parts.thumbnails = m_thumbnails;
    m_api = new ApiController(std::move(parts), this);
    connect(this, &AppController::projectOpened, m_api, [this] { m_api->state()->projectOpened(m_projectName); });
    connect(this, &AppController::projectChanged, m_api, [this] { m_api->state()->setProject(m_projectName); });
}

} // namespace fourclip
