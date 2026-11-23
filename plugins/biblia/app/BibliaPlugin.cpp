#include "BibliaPlugin.h"

#include "Actions.h"
#include "BibleClient.h"
#include "BibleCommands.h"
#include "BibleController.h"
#include "BibleDraftPreview.h"
#include "BibleEvents.h"
#include "BibleStore.h"
#include "LoadedVersions.h"
#include "NetworkTransport.h"
#include "ReadingHub.h"
#include "VersionDownloads.h"
#include "VersionsPanel.h"

#include <QCoreApplication>
#include <QDir>

namespace take::biblia {

namespace {

// Contexto explícito (QT_TRANSLATE_NOOP): o lupdate grava o mesmo que o translate procura.
QString translated(const char *text)
{
    return QCoreApplication::translate("Biblia", text);
}

// Arquivos de qml/ no módulo TakeBiblia (QML_FILES do plugins/biblia/CMakeLists.txt).
QUrl qml(const char *file)
{
    return QUrl(QStringLiteral("qrc:/qt/qml/TakeBiblia/qml/%1").arg(QLatin1String(file)));
}

} // namespace

BibliaPlugin::BibliaPlugin() = default;
BibliaPlugin::~BibliaPlugin() = default;

plugin::Manifest BibliaPlugin::manifest() const
{
    plugin::Manifest manifest;
    manifest.id = Id;
    manifest.name = QStringLiteral("Bíblia");
    manifest.version = QStringLiteral("1.0.0");
    manifest.vendor = QStringLiteral("Meu Hinário");
    manifest.description = translated(QT_TRANSLATE_NOOP("Biblia",
        "Versículos da Bíblia como input, com a referência na tela. Baixe a versão uma vez e use sem internet."));
    manifest.permissions = {QStringLiteral("network:meuhinario.com.br"), QStringLiteral("storage"),
                            QStringLiteral("localServer")};
    manifest.events = {BibleEvents::declaration()};
    return manifest;
}

void BibliaPlugin::activate(plugin::PluginHost &host)
{
    m_host = &host;
    m_root = std::make_unique<QObject>();
    createParts(host, m_root.get());
    const BibleController::Parts parts{m_versions.data(), m_panel.data(), m_hub.data()};
    host.registerController(new BibleController(parts, m_root.get()));
    registerAll();
    m_downloads->refreshCatalog(); // sem internet, fica a última lista gravada
}

void BibliaPlugin::createParts(plugin::PluginHost &host, QObject *root)
{
    const QDir storage(host.storagePath());
    const QString base = qEnvironmentVariable("TAKE_BIBLIA_URL");
    plugincommon::NetworkTransport::Options options;
    options.baseUrl = QUrl(base.isEmpty() ? QStringLiteral("https://meuhinario.com.br") : base);
    options.product = QStringLiteral("BibliaPlugin");
    m_transport = new plugincommon::NetworkTransport(options, root);
    m_client = new BibleClient(m_transport, root);
    m_store = std::make_unique<BibleStore>(storage.filePath(QStringLiteral("library")));
    m_versions = new LoadedVersions(m_store.get(), root);
    m_downloads = new VersionDownloads(m_client, m_store.get(), m_versions, root);
    m_hub = new ReadingHub(&host, m_versions, m_store.get(), storage.filePath(QStringLiteral("frames")), root);
    m_panel = new VersionsPanel(m_downloads, m_store.get(), &host, m_hub, root);
    m_draft = new BibleDraftPreview(&host, m_hub, m_versions, storage.filePath(QStringLiteral("draft-frames")), root);
    QObject::connect(m_downloads, &VersionDownloads::changed, m_hub, &ReadingHub::versionsChanged);
    m_commands = std::make_unique<BibleCommands>(m_hub, m_versions, m_store.get());
}

void BibliaPlugin::deactivate()
{
    m_commands.reset();
    m_root.reset(); // apaga leitura, versões e downloads (os QPointer viram nulos)
    m_store.reset();
    m_host = nullptr;
}

void BibliaPlugin::inputsChanged()
{
    if (m_hub)
        m_hub->syncInputs();
}

bool BibliaPlugin::runAction(const QString &actionId, InputId input)
{
    return m_hub && m_hub->runAction(actionId, input);
}

bool BibliaPlugin::runActionWith(const QString &actionId, InputId input, const QVariantMap &params)
{
    if (params.isEmpty() || !BibleCommands::handles(actionId))
        return runAction(actionId, input);
    return m_commands && m_commands->run(actionId, input, params);
}

bool BibliaPlugin::showDraft(const plugin::Draft &draft)
{
    if (!m_draft || draft.typeId != BibleType)
        return false;
    m_draft->show(draft);
    return true;
}

void BibliaPlugin::clearDraft()
{
    if (m_draft)
        m_draft->clear();
}

void BibliaPlugin::retranslate()
{
    if (m_host)
        registerAll();
    if (m_panel)
        m_panel->retranslate();
    if (m_hub)
        m_hub->versionsChanged(); // a linha do cartão e a fila são refeitas no idioma novo
}

void BibliaPlugin::registerAll()
{
    plugin::InputType type;
    type.typeId = BibleType;
    type.name = translated(QT_TRANSLATE_NOOP("Biblia", "Bíblia"));
    type.category = translated(QT_TRANSLATE_NOOP("Biblia", "Plugins"));
    type.hint = translated(QT_TRANSLATE_NOOP("Biblia", "Versículos por referência, em várias versões"));
    type.formQml = qml("BibleForm.qml");
    type.tabQml = qml("BibleTab.qml");
    type.cardActions = {Actions::Previous, Actions::Toggle, Actions::Next, Actions::OpenWindow};
    type.nextAction = Actions::Next;
    type.previousAction = Actions::Previous;
    type.draftPreview = true;
    m_host->registerInputType(type);
    registerActions();
    m_host->registerSettingsPage(qml("BibleSettings.qml"));
    m_host->registerWindow(qml("BibleWindow.qml"));
}

void BibliaPlugin::registerActions()
{
    const QString prefix = translated(QT_TRANSLATE_NOOP("Biblia", "Bíblia › %1"));
    const auto add = [&](const QString &id, const QString &label, const char *icon) {
        const bool remote = id != Actions::OpenWindow; // janela só na frente do computador
        m_host->registerAction({id, prefix.arg(label), QLatin1String(icon), {}, remote});
    };
    add(Actions::Previous, translated(QT_TRANSLATE_NOOP("Biblia", "Versículo anterior")), "previous");
    add(Actions::Next, translated(QT_TRANSLATE_NOOP("Biblia", "Próximo versículo")), "next");
    add(Actions::Toggle, translated(QT_TRANSLATE_NOOP("Biblia", "Mostrar / ocultar")), "toggle");
    add(Actions::Present, translated(QT_TRANSLATE_NOOP("Biblia", "Mostrar")), "play");
    add(Actions::Stop, translated(QT_TRANSLATE_NOOP("Biblia", "Ocultar")), "stop");
    add(Actions::First, translated(QT_TRANSLATE_NOOP("Biblia", "Voltar ao início da passagem")), "first");
    add(Actions::NextPassage, translated(QT_TRANSLATE_NOOP("Biblia", "Próxima leitura da fila")), "nextHymn");
    add(Actions::PreviousPassage, translated(QT_TRANSLATE_NOOP("Biblia", "Leitura anterior da fila")), "previousHymn");
    add(Actions::OpenWindow, translated(QT_TRANSLATE_NOOP("Biblia", "Abrir janela Bíblia")), "search");
    registerApiActions();
}

// Só pela API do Take (pedem parâmetros): não aparecem em atalhos e gatilhos.
void BibliaPlugin::registerApiActions()
{
    const QString prefix = translated(QT_TRANSLATE_NOOP("Biblia", "Bíblia › %1"));
    const auto add = [&](const QString &id, const QString &label, const QStringList &parameters) {
        m_host->registerAction({id, prefix.arg(label), QStringLiteral("next"), parameters, true});
    };
    const QStringList passage{Actions::ReferenceParam, Actions::VersionParam};
    add(Actions::Open, translated(QT_TRANSLATE_NOOP("Biblia", "Abrir passagem pela referência")), passage);
    add(Actions::QueueAdd, translated(QT_TRANSLATE_NOOP("Biblia", "Pôr passagem na fila")), passage);
    add(Actions::QueueRemove, translated(QT_TRANSLATE_NOOP("Biblia", "Tirar passagem da fila")), {Actions::IndexParam});
    add(Actions::QueueMove, translated(QT_TRANSLATE_NOOP("Biblia", "Mudar a ordem da fila")),
        {Actions::FromParam, Actions::ToParam});
    add(Actions::Verse, translated(QT_TRANSLATE_NOOP("Biblia", "Ir para o versículo")), {Actions::ValueParam});
}

} // namespace take::biblia
