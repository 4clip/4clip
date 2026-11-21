#pragma once

#include "TakePlugin.h"

#include <QObject>
#include <QPointer>

#include <memory>

namespace take::meuhinario {

class AccountService;
class HymnBrowser;
class HymnCommands;
class HymnDraftPreview;
class HymnSource;
class HymnTitleSearch;
class LibraryStore;
class MeuHinarioClient;
class NetworkTransport;
class PresentationHub;

// O que o QML do plugin recebe como `controller`.
class MeuHinarioController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QObject *account READ account CONSTANT)
    Q_PROPERTY(QObject *browser READ browser CONSTANT)
    Q_PROPERTY(QObject *hub READ hub CONSTANT)

public:
    MeuHinarioController(QObject *account, QObject *browser, QObject *hub, QObject *parent = nullptr);
    QObject *account() const { return m_account; }
    QObject *browser() const { return m_browser; }
    QObject *hub() const { return m_hub; }

private:
    QObject *m_account;
    QObject *m_browser;
    QObject *m_hub;
};

// Plugin do Meu Hinário: input Hinário com as letras e as configurações de apresentação da
// conta. Ver docs/plugins/MEU-HINARIO.md.
class MeuHinarioPlugin final : public plugin::TakePlugin
{
public:
    static inline const QString Id = QStringLiteral("br.com.meuhinario");
    static inline const QString HymnalType = QStringLiteral("hymnal");

    MeuHinarioPlugin();
    ~MeuHinarioPlugin() override;

    plugin::Manifest manifest() const override;
    void activate(plugin::PluginHost &host) override;
    void deactivate() override;
    void inputsChanged() override;
    bool runAction(const QString &actionId, InputId input) override;
    bool runActionWith(const QString &actionId, InputId input, const QVariantMap &params) override;
    // Actions::Search (HymnTitleSearch): {"results": [{hymnal, number, title}]}.
    std::optional<QVariantMap> query(const QString &queryId, const QVariantMap &params) override;
    // Prévia do "Adicionar input" (HymnDraftPreview): só lê as apresentações (o hino buscado na
    // rede fica no cache).
    bool showDraft(const plugin::Draft &draft) override;
    void clearDraft() override;
    void retranslate() override;

private:
    void registerAll();
    void registerActions();
    void registerApiActions();

    plugin::PluginHost *m_host = nullptr;
    std::unique_ptr<QObject> m_root; // dono de tudo o que vive enquanto o plugin está ativo
    QPointer<NetworkTransport> m_transport;
    QPointer<MeuHinarioClient> m_client;
    std::unique_ptr<LibraryStore> m_store;
    QPointer<AccountService> m_account;
    QPointer<HymnSource> m_source;
    QPointer<HymnBrowser> m_browser;
    QPointer<PresentationHub> m_hub;
    QPointer<HymnDraftPreview> m_draft;
    std::unique_ptr<HymnCommands> m_commands; // ações com parâmetros (API do Take)
    std::unique_ptr<HymnTitleSearch> m_search; // consulta Actions::Search, com o índice em memória
};

} // namespace take::meuhinario
