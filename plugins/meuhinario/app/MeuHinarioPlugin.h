#pragma once

#include "SyncSchedule.h"
#include "FourclipPlugin.h"

#include <QObject>
#include <QPointer>

#include <chrono>
#include <memory>

namespace fourclip::plugincommon {
class NetworkTransport;
}

namespace fourclip::meuhinario {

class AccountService;
class HymnBrowser;
class HymnCommands;
class HymnDraftPreview;
class HymnDraftStanzas;
class HymnRundownCues;
class HymnSource;
class HymnTitleSearch;
class LibraryStore;
class MeuHinarioClient;
class PresentationHub;
class WindowPlacement;

// O que o QML do plugin recebe como `controller`.
class MeuHinarioController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QObject *account READ account CONSTANT)
    Q_PROPERTY(QObject *browser READ browser CONSTANT)
    Q_PROPERTY(QObject *hub READ hub CONSTANT)
    // Estrofes do primeiro hino do rascunho do "Adicionar input" (HymnDraftStanzas).
    Q_PROPERTY(QObject *draft READ draft CONSTANT)
    // Posição e tamanho da janela Hinário neste computador (WindowPlacement).
    Q_PROPERTY(QObject *placement READ placement CONSTANT)

public:
    // Os objetos que o QML lê; todos do plugin, vivos enquanto ele está ativo.
    struct Parts
    {
        QObject *account = nullptr;
        QObject *browser = nullptr;
        QObject *hub = nullptr;
        QObject *draft = nullptr;
        QObject *placement = nullptr;
    };

    explicit MeuHinarioController(const Parts &parts, QObject *parent = nullptr);
    QObject *account() const { return m_parts.account; }
    QObject *browser() const { return m_parts.browser; }
    QObject *hub() const { return m_parts.hub; }
    QObject *draft() const { return m_parts.draft; }
    QObject *placement() const { return m_parts.placement; }

private:
    Parts m_parts;
};

// Plugin do Meu Hinário: input Hinário com as letras e as configurações de apresentação da
// conta. Ver docs/plugins/MEU-HINARIO.md.
class MeuHinarioPlugin final : public plugin::FourclipPlugin
{
public:
    static inline const QString Id = QStringLiteral("br.com.meuhinario");
    static inline const QString HymnalType = QStringLiteral("hymnal");

    // `syncInterval`: a sincronização automática (15 min; menor nos testes).
    explicit MeuHinarioPlugin(std::chrono::milliseconds syncInterval = SyncSchedule::DefaultInterval);
    ~MeuHinarioPlugin() override;

    plugin::Manifest manifest() const override;
    void activate(plugin::PluginHost &host) override;
    void deactivate() override;
    void inputsChanged() override;
    void frameSizeChanged() override;
    bool runAction(const QString &actionId, InputId input) override;
    bool runActionWith(const QString &actionId, InputId input, const QVariantMap &params) override;
    // Actions::Search (HymnTitleSearch): {"results": [{hymnal, number, title}]};
    // Actions::RundownCuesQuery (HymnRundownCues): {"cues": [{key, label, action, params}]}.
    std::optional<QVariantMap> query(const QString &queryId, const QVariantMap &params) override;
    // Prévia do "Adicionar input" (HymnDraftPreview): só lê as apresentações (o hino buscado na
    // rede fica no cache).
    bool showDraft(const plugin::Draft &draft) override;
    void clearDraft() override;
    void retranslate() override;

private:
    void createParts(plugin::PluginHost &host, QObject *root);
    void connectParts();
    void registerAll();
    void registerActions();
    void registerApiActions();
    void registerRundownActions();

    std::chrono::milliseconds m_syncInterval;
    plugin::PluginHost *m_host = nullptr;
    std::unique_ptr<QObject> m_root; // dono de tudo o que vive enquanto o plugin está ativo
    QPointer<plugincommon::NetworkTransport> m_transport;
    QPointer<MeuHinarioClient> m_client;
    std::unique_ptr<LibraryStore> m_store;
    QPointer<AccountService> m_account;
    QPointer<HymnSource> m_source;
    QPointer<HymnBrowser> m_browser;
    QPointer<PresentationHub> m_hub;
    QPointer<HymnDraftPreview> m_draft;
    QPointer<HymnDraftStanzas> m_stanzas; // estrofes do rascunho, lidas pelo QML do diálogo
    QPointer<WindowPlacement> m_placement;
    std::unique_ptr<HymnCommands> m_commands; // ações com parâmetros (API do 4clip)
    std::unique_ptr<HymnTitleSearch> m_search; // consulta Actions::Search, com o índice em memória
    std::unique_ptr<HymnRundownCues> m_cues; // hinos da fila na Programação do 4clip
};

} // namespace fourclip::meuhinario
