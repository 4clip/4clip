// Plugins do AppController: o registro (com os plugins do 4clip, que entram pelo main), os
// instalados de pacote e a loja. Fora de AppController.cpp para a raiz de composição não crescer.
#include "AppController.h"

#include "ApiState.h"
#include "AppPaths.h"
#include "DraftPreviewController.h"
#include "ExternalPluginsController.h"
#include "InputModel.h"
#include "LanguageController.h"
#include "MediaController.h"
#include "OverlayController.h"
#include "PluginContext.h"
#include "PluginPlatform.h"
#include "PluginRegistry.h"
#include "PluginRundownCues.h"
#include "RundownController.h"
#include "PluginStoreController.h"
#include "ShortcutController.h"
#include "ShortcutRunner.h"
#include "SwitcherController.h"
#include "TriggerController.h"
#include "VideoSettingsController.h"
#include "WebhookEvents.h"

#include <QCoreApplication>
#include <QNetworkAccessManager>

namespace fourclip {

namespace {

// Loja oficial (docs/plugins/LOJA.md, "Loja mínima"): catálogo estático publicado com o site.
const QString OfficialStoreUrl = QStringLiteral("https://4clip.io/loja/");

} // namespace

// Plugins (Configurações › Plugins). Os do 4clip entram pelo main (registerBuiltinPlugins).
void AppController::createPlugins(Engine *engine)
{
    PluginContext::Services services;
    services.inputs = m_inputs;
    services.engine = engine;
    services.secrets = m_secrets.get();
    services.storageRoot = AppPaths::dataFolder(QStringLiteral("plugins")); // com FOURCLIP_SETTINGS, ao lado do .ini
    services.onAir = [this] { return inputsOnAir(); };
    services.live = [this] { return inputsLive(); };
    services.isReservedEvent = &WebhookEvents::isReserved; // nenhum plugin publica stream.started
    services.isReservedStateKey = &ApiState::isReservedKey; // nem um estado "program"
    m_plugins = new PluginRegistry(m_settings, std::move(services), this);
    // Os plugins desenham na resolução do projeto (PluginHost::frameSize), sem esticar.
    const auto applyFrameSize = [this] {
        const VideoFormat &format = m_videoSettings->format();
        m_plugins->setFrameSize({format.width, format.height});
    };
    applyFrameSize();
    connect(m_videoSettings, &VideoSettingsController::changed, m_plugins, applyFrameSize);
    m_shortcutRunner->setPluginActions(m_plugins);
    m_media->setPluginActions(m_plugins); // ‹ › sob os monitores para o Hinário

    m_triggers->setPluginActions(m_plugins);
    m_shortcuts->setPluginActions(m_plugins);
    m_draftPreview->setPluginDrafts(m_plugins->drafts()); // solto no ~AppController
    m_rundownCues = std::make_unique<PluginRundownCues>(m_plugins);
    m_rundown->setCues(m_rundownCues.get()); // solto no ~AppController
    connect(m_plugins, &PluginRegistry::changed, m_shortcuts, &ShortcutController::pluginActionsChanged);
    createInstalledPlugins();
}

// Plugins instalados e a loja. Os instalados entram no registro pelo main (loadInstalled), antes
// do activateSaved; uma versão nova espera o plugin sair do program e dos overlays.
void AppController::createInstalledPlugins()
{
    const auto onAir = [this] { return inputsLive(); };
    m_externalPlugins = new ExternalPluginsController({m_settings, m_plugins, m_inputs, onAir,
                                                       ExternalPluginsController::defaultRoot(), {}},
                                                      this);
    connect(m_switcher, &SwitcherController::programIdChanged, m_externalPlugins,
            &ExternalPluginsController::applyPendingVersions);
    connect(m_overlays, &OverlayController::channelsChanged, m_externalPlugins,
            &ExternalPluginsController::applyPendingVersions);
    connect(m_externalPlugins, &ExternalPluginsController::failed, this, &AppController::showError);
    connect(m_externalPlugins, &ExternalPluginsController::installed, this,
            [this](const QString &name) { showNotice(tr("%1 instalado.").arg(name)); });
    m_pluginStore = new PluginStoreController({m_settings, new QNetworkAccessManager(this), m_externalPlugins,
                                               QCoreApplication::applicationVersion(),
                                               plugin::packages::PluginPlatform::current(), {},
                                               m_language->effective(), OfficialStoreUrl},
                                              this);
    connect(m_pluginStore, &PluginStoreController::failed, this, &AppController::showError);
}

} // namespace fourclip
