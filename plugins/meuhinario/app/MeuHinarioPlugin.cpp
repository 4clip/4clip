#include "MeuHinarioPlugin.h"

#include "AccountService.h"
#include "Actions.h"
#include "HymnBrowser.h"
#include "HymnCommands.h"
#include "HymnDraftPreview.h"
#include "HymnDraftStanzas.h"
#include "HymnEvents.h"
#include "HymnRundownCues.h"
#include "HymnSource.h"
#include "HymnTitleSearch.h"
#include "LibraryStore.h"
#include "MeuHinarioClient.h"
#include "MeuHinarioServer.h"
#include "TransportAliases.h"
#include "PresentationHub.h"
#include "SyncSchedule.h"
#include "WindowPlacement.h"

#include <QCoreApplication>
#include <QDir>

namespace fourclip::meuhinario {

namespace {

// Contexto explícito (QT_TRANSLATE_NOOP): o lupdate grava o mesmo que o translate procura.
QString translated(const char *text)
{
    return QCoreApplication::translate("MeuHinario", text);
}

QUrl qml(const char *file)
{
    return QUrl(QStringLiteral("qrc:/qt/qml/FourclipMeuHinario/qml/%1").arg(QLatin1String(file)));
}

} // namespace

MeuHinarioController::MeuHinarioController(const Parts &parts, QObject *parent)
    : QObject(parent)
    , m_parts(parts)
{
}

MeuHinarioPlugin::MeuHinarioPlugin(std::chrono::milliseconds syncInterval)
    : m_syncInterval(syncInterval)
{
}

MeuHinarioPlugin::~MeuHinarioPlugin() = default;

plugin::Manifest MeuHinarioPlugin::manifest() const
{
    plugin::Manifest manifest;
    manifest.id = Id;
    manifest.name = QStringLiteral("Meu Hinário");
    manifest.version = QStringLiteral("1.0.0");
    manifest.vendor = QStringLiteral("Meu Hinário");
    manifest.description = translated(QT_TRANSLATE_NOOP("MeuHinario", "Hinos do Meu Hinário como input, com as configurações de apresentação da sua conta."));
    manifest.permissions = {QStringLiteral("network:meuhinario.com.br"), QStringLiteral("secrets"),
                            QStringLiteral("storage"), QStringLiteral("localServer")};
    manifest.events = {HymnEvents::declaration()};
    return manifest;
}

void MeuHinarioPlugin::activate(plugin::PluginHost &host)
{
    m_host = &host;
    m_root = std::make_unique<QObject>();
    createParts(host, m_root.get());
    connectParts();
    const MeuHinarioController::Parts parts{m_account.data(), m_browser.data(), m_hub.data(), m_stanzas.data(),
                                            m_placement.data()};
    host.registerController(new MeuHinarioController(parts, m_root.get()));
    registerAll();
    m_account->sync();
    // A cada 15 min; sem conta ou com rodada em andamento, o sync não faz nada.
    new SyncSchedule(m_syncInterval, [account = m_account] {
        if (account)
            account->sync();
    }, m_root.get());
}

void MeuHinarioPlugin::createParts(plugin::PluginHost &host, QObject *root)
{
    const QDir storage(host.storagePath());
    m_transport = new NetworkTransport(
        plugincommon::meuHinarioServer("FOURCLIP_MEUHINARIO_URL", QStringLiteral("MeuHinarioPlugin")), root);
    m_client = new MeuHinarioClient(m_transport, root);
    m_store = std::make_unique<LibraryStore>(storage.filePath(QStringLiteral("library")));
    m_account = new AccountService(&host, m_client, m_store.get(), root);
    m_source = new HymnSource(m_client, m_store.get(), root);
    m_browser = new HymnBrowser(m_source, m_client, m_store.get(), root);
    m_hub = new PresentationHub(&host, m_source, m_store.get(), storage.filePath(QStringLiteral("frames")), root);
    m_stanzas = new HymnDraftStanzas(root);
    m_draft = new HymnDraftPreview(&host, m_hub, m_source, m_stanzas, storage.filePath(QStringLiteral("draft-frames")),
                                   root);
    m_placement = new WindowPlacement(storage.filePath(QStringLiteral("window.json")), root);
    m_commands = std::make_unique<HymnCommands>(m_hub, m_store.get());
    m_search = std::make_unique<HymnTitleSearch>(m_store.get());
    m_cues = std::make_unique<HymnRundownCues>(m_hub, m_store.get());
}

void MeuHinarioPlugin::connectParts()
{
    QObject::connect(m_account, &AccountService::libraryChanged, m_hub, &PresentationHub::redrawAll);
    QObject::connect(m_account, &AccountService::libraryChanged, m_browser, &HymnBrowser::refresh);
    QObject::connect(m_account, &AccountService::libraryChanged, m_draft, &HymnDraftPreview::libraryChanged);
}

void MeuHinarioPlugin::deactivate()
{
    m_commands.reset();
    m_search.reset();
    m_cues.reset();
    m_root.reset(); // apaga conta, busca, apresentações (os QPointer viram nulos)
    m_store.reset();
    m_host = nullptr;
}

void MeuHinarioPlugin::inputsChanged()
{
    if (m_hub)
        m_hub->syncInputs();
}

// Quadros e páginas na resolução nova do projeto (SlideOutput lê PluginHost::frameSize).
void MeuHinarioPlugin::frameSizeChanged()
{
    if (m_hub)
        m_hub->redrawAll();
}

bool MeuHinarioPlugin::runAction(const QString &actionId, InputId input)
{
    return m_hub && m_hub->runAction(actionId, input);
}

// Parâmetros a mais numa ação que não os usa são ignorados (meuhinario.next&value=1 avança).
bool MeuHinarioPlugin::runActionWith(const QString &actionId, InputId input, const QVariantMap &params)
{
    if (actionId == Actions::Cue)
        return m_cues && m_cues->run(input, params);
    if (params.isEmpty() || !HymnCommands::handles(actionId))
        return runAction(actionId, input);
    return m_commands && m_commands->run(actionId, input, params);
}

std::optional<QVariantMap> MeuHinarioPlugin::query(const QString &queryId, const QVariantMap &params)
{
    if (queryId == Actions::RundownCuesQuery && m_cues)
        return m_cues->offers(HymnRundownCues::inputOf(params));
    if (queryId != Actions::Search || !m_search)
        return std::nullopt;
    return QVariantMap{{QStringLiteral("results"), m_search->find(HymnTitleSearch::requestFrom(params))}};
}

bool MeuHinarioPlugin::showDraft(const plugin::Draft &draft)
{
    if (!m_draft || draft.typeId != HymnalType)
        return false;
    m_draft->show(draft);
    return true;
}

void MeuHinarioPlugin::clearDraft()
{
    if (m_draft)
        m_draft->clear();
}

void MeuHinarioPlugin::retranslate()
{
    if (m_host)
        registerAll();
    if (m_stanzas)
        m_stanzas->retranslate();
}

void MeuHinarioPlugin::registerAll()
{
    plugin::InputType type;
    type.typeId = HymnalType;
    type.name = translated(QT_TRANSLATE_NOOP("MeuHinario", "Hinário"));
    type.category = translated(QT_TRANSLATE_NOOP("MeuHinario", "Plugins"));
    type.hint = translated(QT_TRANSLATE_NOOP("MeuHinario", "Letras do Meu Hinário, tela por tela"));
    type.formQml = qml("HymnalForm.qml");
    type.tabQml = qml("HymnalTab.qml");
    type.cardActions = {Actions::First, Actions::Previous, Actions::Toggle, Actions::Next, Actions::OpenWindow};
    type.nextAction = Actions::Next;
    type.previousAction = Actions::Previous;
    type.firstAction = Actions::First;
    type.draftPreview = true;
    type.draftControlsQml = qml("HymnalDraftControls.qml");
    type.rundownCuesQuery = Actions::RundownCuesQuery;
    m_host->registerInputType(type);
    registerActions();
    m_host->registerSettingsPage(qml("MeuHinarioSettings.qml"));
    m_host->registerWindow(qml("HymnalWindow.qml"));
}

void MeuHinarioPlugin::registerActions()
{
    const QString prefix = translated(QT_TRANSLATE_NOOP("MeuHinario", "Meu Hinário › %1"));
    const auto add = [&](const QString &id, const QString &label, const char *icon) {
        const bool remote = id != Actions::OpenWindow; // janela só na frente do computador
        m_host->registerAction({id, prefix.arg(label), QLatin1String(icon), {}, remote});
    };
    add(Actions::Previous, translated(QT_TRANSLATE_NOOP("MeuHinario", "Tela anterior")), "previous");
    add(Actions::Toggle, translated(QT_TRANSLATE_NOOP("MeuHinario", "Apresentar / parar")), "toggle");
    add(Actions::Next, translated(QT_TRANSLATE_NOOP("MeuHinario", "Próxima tela")), "next");
    add(Actions::Present, translated(QT_TRANSLATE_NOOP("MeuHinario", "Apresentar")), "play");
    add(Actions::Stop, translated(QT_TRANSLATE_NOOP("MeuHinario", "Parar de apresentar")), "stop");
    add(Actions::NextHymn, translated(QT_TRANSLATE_NOOP("MeuHinario", "Próximo hino da fila")), "nextHymn");
    add(Actions::PreviousHymn, translated(QT_TRANSLATE_NOOP("MeuHinario", "Hino anterior da fila")), "previousHymn");
    add(Actions::First, translated(QT_TRANSLATE_NOOP("MeuHinario", "Voltar à primeira tela")), "first");
    add(Actions::OpenWindow, translated(QT_TRANSLATE_NOOP("MeuHinario", "Abrir janela Hinário")), "search");
    registerApiActions();
}

// Só pela API do 4clip (pedem parâmetros): não aparecem em atalhos e gatilhos.
void MeuHinarioPlugin::registerApiActions()
{
    const QString prefix = translated(QT_TRANSLATE_NOOP("MeuHinario", "Meu Hinário › %1"));
    const auto add = [&](const QString &id, const QString &label, const QStringList &parameters) {
        m_host->registerAction({id, prefix.arg(label), QStringLiteral("next"), parameters, true});
    };
    add(Actions::Stanza, translated(QT_TRANSLATE_NOOP("MeuHinario", "Ir para a estrofe")), {Actions::ValueParam});
    add(Actions::Open, translated(QT_TRANSLATE_NOOP("MeuHinario", "Abrir hino pelo número")),
        {Actions::NumberParam, Actions::HymnalParam});
    add(Actions::QueueAdd, translated(QT_TRANSLATE_NOOP("MeuHinario", "Pôr hino na fila")),
        {Actions::NumberParam, Actions::HymnalParam});
    add(Actions::QueueRemove, translated(QT_TRANSLATE_NOOP("MeuHinario", "Tirar hino da fila")), {Actions::IndexParam});
    add(Actions::QueueMove, translated(QT_TRANSLATE_NOOP("MeuHinario", "Mudar a ordem da fila")),
        {Actions::FromParam, Actions::ToParam});
    registerRundownActions();
}

// Só a Programação do 4clip (HymnRundownCues): fica fora da API (remote = false).
void MeuHinarioPlugin::registerRundownActions()
{
    const QString prefix = translated(QT_TRANSLATE_NOOP("MeuHinario", "Meu Hinário › %1"));
    m_host->registerAction({Actions::Cue, prefix.arg(translated(QT_TRANSLATE_NOOP("MeuHinario", "Abrir hino da Programação"))),
                            QStringLiteral("play"), {Actions::HymnParam}, false});
}

} // namespace fourclip::meuhinario
