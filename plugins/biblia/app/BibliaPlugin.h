#pragma once

#include "FourclipPlugin.h"

#include <QObject>
#include <QPointer>

#include <memory>

namespace fourclip::plugincommon {
class NetworkTransport;
}

namespace fourclip::biblia {

class BibleClient;
class BibleCommands;
class BibleDraftPreview;
class BibleStore;
class LoadedVersions;
class ReadingHub;
class VersionDownloads;
class VersionsPanel;

// Plugin Bíblia: input com versículos por referência, em várias versões baixadas do Meu Hinário
// (sem conta) e usadas sem internet. Separado do plugin Meu Hinário (não lê dado dele). Ver o
// desenho em docs/plugins/BIBLIA.md.
class BibliaPlugin final : public plugin::FourclipPlugin
{
public:
    static inline const QString Id = QStringLiteral("br.com.meuhinario.biblia");
    static inline const QString BibleType = QStringLiteral("bible");

    BibliaPlugin();
    ~BibliaPlugin() override;

    plugin::Manifest manifest() const override;
    void activate(plugin::PluginHost &host) override;
    void deactivate() override;
    void inputsChanged() override;
    void frameSizeChanged() override;
    bool runAction(const QString &actionId, InputId input) override;
    // Parâmetros a mais numa ação que não os usa são ignorados (biblia.next&value=1 avança).
    bool runActionWith(const QString &actionId, InputId input, const QVariantMap &params) override;
    // Prévia do "Adicionar input" (BibleDraftPreview): só lê a leitura e as versões.
    bool showDraft(const plugin::Draft &draft) override;
    void clearDraft() override;
    void retranslate() override;

private:
    void createParts(plugin::PluginHost &host, QObject *root);
    void registerAll();
    void registerActions();
    void registerApiActions();

    plugin::PluginHost *m_host = nullptr;
    std::unique_ptr<QObject> m_root; // dono de tudo o que vive enquanto o plugin está ativo
    std::unique_ptr<BibleStore> m_store;
    QPointer<plugincommon::NetworkTransport> m_transport;
    QPointer<BibleClient> m_client;
    QPointer<LoadedVersions> m_versions;
    QPointer<VersionDownloads> m_downloads;
    QPointer<ReadingHub> m_hub;
    QPointer<VersionsPanel> m_panel;
    QPointer<BibleDraftPreview> m_draft;
    std::unique_ptr<BibleCommands> m_commands; // ações com parâmetros (API do 4clip)
};

} // namespace fourclip::biblia
