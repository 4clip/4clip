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

namespace take::placar {

namespace {

QString translated(const char *text)
{
    return PlacarTexts::translated(text);
}

// Arquivos de qml/ no módulo TakePlacar (QML_FILES do plugins/placar/CMakeLists.txt).
QUrl qml(const char *file)
{
    return QUrl(QStringLiteral("qrc:/qt/qml/TakePlacar/qml/%1").arg(QLatin1String(file)));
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
    manifest.vendor = QStringLiteral("Take");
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
    m_hub = new MatchHub(&host, storage.filePath(QStringLiteral("frames")), ClockSource::system(), m_root.get());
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

void PlacarPlugin::registerActions()
{
    const QString prefix = translated(QT_TRANSLATE_NOOP("Placar", "Placar › %1"));
    const auto add = [&](const QString &id, const char *label, const char *icon) {
        m_host->registerAction({id, prefix.arg(translated(label)), QLatin1String(icon), {}, true});
    };
    add(Actions::HomePlus, QT_TRANSLATE_NOOP("Placar", "Casa +1"), "plus");
    add(Actions::AwayPlus, QT_TRANSLATE_NOOP("Placar", "Visitante +1"), "plus");
    add(Actions::HomeMinus, QT_TRANSLATE_NOOP("Placar", "Casa −1"), "minus");
    add(Actions::AwayMinus, QT_TRANSLATE_NOOP("Placar", "Visitante −1"), "minus");
    add(Actions::HomePlus2, QT_TRANSLATE_NOOP("Placar", "Casa +2"), "plus");
    add(Actions::HomePlus3, QT_TRANSLATE_NOOP("Placar", "Casa +3"), "plus");
    add(Actions::AwayPlus2, QT_TRANSLATE_NOOP("Placar", "Visitante +2"), "plus");
    add(Actions::AwayPlus3, QT_TRANSLATE_NOOP("Placar", "Visitante +3"), "plus");
    add(Actions::ClockToggle, QT_TRANSLATE_NOOP("Placar", "Relógio: iniciar / pausar"), "toggle");
    add(Actions::ClockStart, QT_TRANSLATE_NOOP("Placar", "Relógio: iniciar"), "play");
    add(Actions::ClockPause, QT_TRANSLATE_NOOP("Placar", "Relógio: pausar"), "stop");
    add(Actions::NextPeriod, QT_TRANSLATE_NOOP("Placar", "Próximo período"), "next");
    add(Actions::PreviousPeriod, QT_TRANSLATE_NOOP("Placar", "Período anterior"), "previous");
    add(Actions::AddedPlus, QT_TRANSLATE_NOOP("Placar", "Acréscimos +1 min"), "plus");
    add(Actions::AddedMinus, QT_TRANSLATE_NOOP("Placar", "Acréscimos −1 min"), "minus");
    add(Actions::Undo, QT_TRANSLATE_NOOP("Placar", "Desfazer a última mudança"), "previous");
    add(Actions::Reset, QT_TRANSLATE_NOOP("Placar", "Zerar o jogo"), "stop");
    // Janela: só na frente do computador (remote = false).
    m_host->registerAction({Actions::OpenWindow, prefix.arg(translated(QT_TRANSLATE_NOOP("Placar", "Abrir janela Placar"))),
                            QStringLiteral("open"), {}, false});
    registerApiActions();
}

// Só pela API do Take (pedem parâmetros): não aparecem em atalhos e gatilhos.
void PlacarPlugin::registerApiActions()
{
    const QString prefix = translated(QT_TRANSLATE_NOOP("Placar", "Placar › %1"));
    const auto add = [&](const QString &id, const char *label, const QStringList &parameters) {
        m_host->registerAction({id, prefix.arg(translated(label)), QStringLiteral("next"), parameters, true});
    };
    add(Actions::SetScore, QT_TRANSLATE_NOOP("Placar", "Pontos do time"), {Actions::TeamParam, Actions::ValueParam});
    add(Actions::SetClock, QT_TRANSLATE_NOOP("Placar", "Acertar o relógio"), {Actions::ValueParam});
    add(Actions::SetPeriod, QT_TRANSLATE_NOOP("Placar", "Ir para o período"), {Actions::ValueParam});
    add(Actions::SetAdded, QT_TRANSLATE_NOOP("Placar", "Acréscimos em minutos"), {Actions::ValueParam});
}

} // namespace take::placar
