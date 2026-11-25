#include "PlacarPlugin.h"

#include "ClockSource.h"
#include "MatchCommands.h"
#include "MatchHub.h"
#include "OnAirWatch.h"
#include "PlacarActions.h"
#include "PlacarTexts.h"
#include "ScoreboardController.h"
#include "ScoreboardDraftPreview.h"
#include "ScoreboardEvents.h"

#include <QDir>

namespace fourclip::placar {

namespace {

QString translated(const char *text)
{
    return PlacarTexts::translated(text);
}

// A saída (quadros e página) e a retomada (recovery.json) do jogo, na pasta do plugin.
MatchHub::Parts hubParts(plugin::PluginHost &host)
{
    const QDir storage(host.storagePath());
    MatchHub::Parts parts;
    parts.output = std::make_unique<ScoreboardOutput>(&host, storage.filePath(QStringLiteral("frames")));
    parts.resume = std::make_unique<ResumeFlow>(
        std::make_unique<RecoveryStore>(storage.filePath(RecoveryStore::FileName)));
    return parts;
}

// Arquivos de qml/ no módulo FourclipPlacar (QML_FILES do plugins/placar/CMakeLists.txt).
QUrl qml(const char *file)
{
    return QUrl(QStringLiteral("qrc:/qt/qml/FourclipPlacar/qml/%1").arg(QLatin1String(file)));
}

} // namespace

PlacarPlugin::PlacarPlugin() = default;
PlacarPlugin::~PlacarPlugin() = default;

plugin::Manifest PlacarPlugin::manifest() const
{
    plugin::Manifest manifest;
    manifest.id = Id;
    manifest.name = translated(QT_TRANSLATE_NOOP("Placar", "Placar")); // não é marca: traduzido
    manifest.version = QStringLiteral("1.0.0");
    manifest.vendor = QStringLiteral("4clip");
    manifest.description = translated(QT_TRANSLATE_NOOP("Placar",
        "Placar com times, pontos, períodos e cronômetro, para jogos e campeonatos."));
    manifest.permissions = {QStringLiteral("storage"), QStringLiteral("localServer")};
    manifest.events = {ScoreboardEvents::declaration()};
    return manifest;
}

void PlacarPlugin::activate(plugin::PluginHost &host)
{
    m_host = &host;
    m_root = std::make_unique<QObject>();
    const QDir storage(host.storagePath());
    m_hub = new MatchHub(&host, hubParts(host), ClockSource::system(), m_root.get());
    m_draft = new ScoreboardDraftPreview(&host, m_hub, storage.filePath(QStringLiteral("draft-frames")), m_root.get());
    QPointer<MatchHub> hub = m_hub;
    m_onAir = new OnAirWatch(&host, [hub](InputId input) { return hub && hub->contains(input); }, m_root.get());
    m_controller = new ScoreboardController(m_hub, m_onAir, m_root.get());
    host.registerController(m_controller);
    registerAll();
}

void PlacarPlugin::deactivate()
{
    m_root.reset(); // apaga jogo, saída e servidor local (os QPointer viram nulos)
    m_host = nullptr;
}

void PlacarPlugin::inputsChanged()
{
    if (m_hub)
        m_hub->syncInputs();
}

bool PlacarPlugin::runAction(const QString &actionId, InputId input)
{
    if (actionId == Actions::OpenWindow) {
        if (m_controller)
            m_controller->setWindowOpen(true); // sem placar no preset, a janela diz como adicionar
        return !m_controller.isNull();
    }
    return m_hub && m_hub->runAction(actionId, input);
}

bool PlacarPlugin::runActionWith(const QString &actionId, InputId input, const QVariantMap &params)
{
    if (params.isEmpty() && MatchCommands::needsParameters(actionId))
        return false;
    return m_hub && m_hub->runActionWith(actionId, input, params);
}

bool PlacarPlugin::showDraft(const plugin::Draft &draft)
{
    if (!m_draft || draft.typeId != ScoreboardType)
        return false;
    m_draft->show(draft);
    return true;
}

void PlacarPlugin::clearDraft()
{
    if (m_draft)
        m_draft->clear();
}

void PlacarPlugin::retranslate()
{
    if (m_host)
        registerAll();
    if (m_hub)
        m_hub->retranslate(); // linha do cartão, quadro e estado da API no idioma novo
    if (m_controller)
        m_controller->retranslate();
}

// Tipo com formulário, aba e botões do cartão; a janela Placar; sem página em Configurações.
void PlacarPlugin::registerAll()
{
    plugin::InputType type;
    type.typeId = ScoreboardType;
    type.name = translated(QT_TRANSLATE_NOOP("Placar", "Placar"));
    type.category = translated(QT_TRANSLATE_NOOP("Placar", "Plugins"));
    type.hint = translated(QT_TRANSLATE_NOOP("Placar", "Pontos, períodos e cronômetro do jogo"));
    type.formQml = qml("ScoreboardForm.qml");
    type.tabQml = qml("ScoreboardTab.qml");
    type.cardActions = {Actions::HomePlus, Actions::ClockToggle, Actions::AwayPlus, Actions::OpenWindow};
    type.draftPreview = true;
    m_host->registerInputType(type);
    registerActions();
    m_host->registerWindow(qml("ScoreboardWindow.qml"));
}

// As ações do jogo vêm da tabela do MatchCommands (as com parâmetro só pela API do 4clip: não
// aparecem em atalhos e gatilhos); a da janela, só na frente do computador (remote = false).
void PlacarPlugin::registerActions()
{
    const QString prefix = translated(QT_TRANSLATE_NOOP("Placar", "Placar › %1"));
    for (const MatchCommands::Command &command : MatchCommands::all()) {
        m_host->registerAction({command.id, prefix.arg(translated(command.label)), QLatin1String(command.icon),
                                command.parameters, true});
    }
    m_host->registerAction({Actions::OpenWindow, prefix.arg(translated(QT_TRANSLATE_NOOP("Placar", "Abrir janela Placar"))),
                            QStringLiteral("open"), {}, false});
}

} // namespace fourclip::placar
