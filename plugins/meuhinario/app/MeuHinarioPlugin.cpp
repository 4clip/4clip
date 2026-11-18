#include "MeuHinarioPlugin.h"

#include "AccountService.h"
#include "Actions.h"
#include "HymnBrowser.h"
#include "HymnSource.h"
#include "LibraryStore.h"
#include "MeuHinarioClient.h"
#include "NetworkTransport.h"
#include "PresentationHub.h"

#include <QCoreApplication>
#include <QDir>

namespace take::meuhinario {

namespace {

QString tr(const char *text)
{
    return QCoreApplication::translate("MeuHinario", text);
}

QUrl qml(const char *file)
{
    return QUrl(QStringLiteral("qrc:/qt/qml/TakeMeuHinario/qml/%1").arg(QLatin1String(file)));
}

} // namespace

MeuHinarioController::MeuHinarioController(QObject *account, QObject *browser, QObject *hub, QObject *parent)
    : QObject(parent)
    , m_account(account)
    , m_browser(browser)
    , m_hub(hub)
{
}

MeuHinarioPlugin::MeuHinarioPlugin() = default;
MeuHinarioPlugin::~MeuHinarioPlugin() = default;

plugin::Manifest MeuHinarioPlugin::manifest() const
{
    plugin::Manifest manifest;
    manifest.id = Id;
    manifest.name = QStringLiteral("Meu Hinário");
    manifest.version = QStringLiteral("1.0.0");
    manifest.vendor = QStringLiteral("Meu Hinário");
    manifest.description = tr("Hinos do Meu Hinário como input, com as configurações de apresentação da sua conta.");
    manifest.permissions = {QStringLiteral("network:meuhinario.com.br"), QStringLiteral("secrets"),
                            QStringLiteral("storage")};
    return manifest;
}

void MeuHinarioPlugin::activate(plugin::PluginHost &host)
{
    m_host = &host;
    m_root = std::make_unique<QObject>();
    QObject *root = m_root.get();
    const QString base = qEnvironmentVariable("TAKE_MEUHINARIO_URL");
    NetworkTransport::Options options;
    if (!base.isEmpty())
        options.baseUrl = QUrl(base);
    m_transport = new NetworkTransport(options, root);
    m_client = new MeuHinarioClient(m_transport, root);
    m_store = std::make_unique<LibraryStore>(QDir(host.storagePath()).filePath(QStringLiteral("library")));
    m_account = new AccountService(&host, m_client, m_store.get(), root);
    m_source = new HymnSource(m_client, m_store.get(), root);
    m_browser = new HymnBrowser(m_source, m_client, m_store.get(), root);
    m_hub = new PresentationHub(&host, m_source, m_store.get(), QDir(host.storagePath()).filePath(QStringLiteral("frames")),
                                root);
    QObject::connect(m_account, &AccountService::libraryChanged, m_hub, &PresentationHub::redrawAll);
    QObject::connect(m_account, &AccountService::libraryChanged, m_browser, &HymnBrowser::refresh);
    host.registerController(new MeuHinarioController(m_account, m_browser, m_hub, root));
    registerAll();
    m_account->sync();
}

void MeuHinarioPlugin::deactivate()
{
    m_root.reset(); // apaga conta, busca, apresentações (os QPointer viram nulos)
    m_store.reset();
    m_host = nullptr;
}

void MeuHinarioPlugin::inputsChanged()
{
    if (m_hub)
        m_hub->syncInputs();
}

bool MeuHinarioPlugin::runAction(const QString &actionId, InputId input)
{
    return m_hub && m_hub->runAction(actionId, input);
}

void MeuHinarioPlugin::retranslate()
{
    if (m_host)
        registerAll();
}

void MeuHinarioPlugin::registerAll()
{
    plugin::InputType type;
    type.typeId = HymnalType;
    type.name = tr("Hinário");
    type.category = tr("Plugins");
    type.hint = tr("Letras do Meu Hinário, tela por tela");
    type.formQml = qml("HymnalForm.qml");
    type.tabQml = qml("HymnalTab.qml");
    type.cardActions = {Actions::Previous, Actions::Toggle, Actions::Next, Actions::OpenWindow};
    type.nextAction = Actions::Next;
    type.previousAction = Actions::Previous;
    m_host->registerInputType(type);
    registerActions();
    m_host->registerSettingsPage(qml("MeuHinarioSettings.qml"));
    m_host->registerWindow(qml("HymnalWindow.qml"));
}

void MeuHinarioPlugin::registerActions()
{
    const QString prefix = tr("Meu Hinário › %1");
    const auto add = [&](const QString &id, const QString &label, const char *icon) {
        m_host->registerAction({id, prefix.arg(label), QLatin1String(icon)});
    };
    add(Actions::Previous, tr("Tela anterior"), "previous");
    add(Actions::Toggle, tr("Apresentar / parar"), "toggle");
    add(Actions::Next, tr("Próxima tela"), "next");
    add(Actions::Present, tr("Apresentar"), "play");
    add(Actions::Stop, tr("Parar de apresentar"), "stop");
    add(Actions::NextHymn, tr("Próximo hino da fila"), "nextHymn");
    add(Actions::PreviousHymn, tr("Hino anterior da fila"), "previousHymn");
    add(Actions::First, tr("Voltar à primeira tela"), "first");
    add(Actions::OpenWindow, tr("Abrir janela Hinário"), "search");
}

} // namespace take::meuhinario
