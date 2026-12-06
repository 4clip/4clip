#include "AppController.h"
#include "BasicTemplates.h"
#include "BibliaPlugin.h"
#include "CrashDump.h"
#include "ExternalPluginsController.h"
#include "IncomingLinks.h"
#include "LanguageController.h"
#include "LegacyAiroData.h"
#include "LogFile.h"
#include "LogFolder.h"
#include "Logging.h"
#include "MeuHinarioPlugin.h"
#include "PackageQmlGuard.h"
#include "PluginRegistry.h"
#include "PresetLinkController.h"
#include "PresetsController.h"
#include "ProcessPriority.h"
#include "SampleRateController.h"
#include "ShortcutKeyFilter.h"
#include "UiStallWatch.h"
#include "SimulatedEngine.h"
#include "UrlEventHandlerGuard.h"

#ifdef FOURCLIP_WITH_LIBOBS
#include "ObsEngine.h"
#include "ObsWindowSystem.h"
#endif

#include <QCoreApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSettings>
#include <QSysInfo>
#include <QTimer>
#include <QtQml/qqmlextensionplugin.h>

#include <memory>

// A interface e os tipos C++ vivem no módulo QML estático FourclipUi.
Q_IMPORT_QML_PLUGIN(FourclipUiPlugin)
// Plugins que vêm com o 4clip (QML deles em módulos próprios).
Q_IMPORT_QML_PLUGIN(FourclipMeuHinarioPlugin)
Q_IMPORT_QML_PLUGIN(FourclipBibliaPlugin)

namespace {

void describeApplication()
{
    QGuiApplication::setApplicationName(QStringLiteral("4clip"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("4clip"));
    QGuiApplication::setOrganizationName(QStringLiteral("4clip"));
    QGuiApplication::setApplicationVersion(QStringLiteral(FOURCLIP_VERSION));

    // Estilo "Basic": todos os controles são desenhados com o tema do 4clip.
    QQuickStyle::setStyle(QStringLiteral("Basic"));

#ifndef Q_OS_MACOS
    // Ícone da janela e da barra de tarefas. No macOS o ícone vem do bundle (4clip.icns).
    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/branding/fourclip-icon.png")));
    // Liga a janela ao atalho io.fourclip.studio.desktop (ícone no Wayland).
    QGuiApplication::setDesktopFileName(QStringLiteral("io.fourclip.studio"));
#endif
}

// Linha de início do log. Tem acento de propósito: o smoke test do Windows confere por ela que o
// log sai em UTF-8 (manifesto com activeCodePage, resources/4clip.manifest).
void logStart()
{
    qCInfo(lcApp).noquote() << QStringLiteral("4clip %1: sessão iniciada").arg(QCoreApplication::applicationVersion());
    qCInfo(lcApp).noquote() << "Sistema:" << QSysInfo::prettyProductName() << QSysInfo::currentCpuArchitecture();
}

// Log em arquivo e minidump das quedas, na pasta de logs (Ajuda › Abrir pasta de logs). No Windows
// o 4clip é um app de janela: sem isto, uma queda não deixa rastro nenhum.
void startDiagnostics(fourclip::LogFile &log)
{
    const QString folder = fourclip::LogFolder::path();
    if (log.open())
        log.install();
    fourclip::LogFolder::keepNewest(folder, QString::fromLatin1(fourclip::CrashDump::NameFilter),
                                    fourclip::CrashDump::DumpsKept - 1);
    fourclip::CrashDump::install(folder, &fourclip::LogFile::flushInstalledAfterCrash);
    log.setFatalHook(fourclip::CrashDump::writeNow);
    fourclip::ProcessPriority::keepFullSpeed();
}

void loadInterface(QQmlApplicationEngine &qml)
{
    QObject::connect(
        &qml, &QQmlApplicationEngine::objectCreationFailed, QCoreApplication::instance(),
        [] { QCoreApplication::exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    qml.loadFromModule("FourclipUi", "Main");
}

// Ferramenta de desenvolvimento: rola as áreas roláveis visíveis (páginas das Configurações) até
// `offset` px, para capturar o fim de uma página maior que a janela (FOURCLIP_SCREENSHOT_SCROLL).
void scrollFlickables(QQuickItem *item, qreal offset)
{
    for (QQuickItem *child : item->childItems()) {
        const qreal room = child->property("contentHeight").toReal() - child->height();
        if (child->isVisible() && child->inherits("QQuickFlickable") && room > 1)
            child->setProperty("contentY", qMin(offset, room));
        scrollFlickables(child, offset);
    }
}

// Ferramenta de desenvolvimento: com FOURCLIP_SCREENSHOT=arquivo.png, salva a janela principal
// e fecha. Serve para comparar com o mockup e para checagens visuais automáticas.
// FOURCLIP_SCREENSHOT_DELAY_MS espera mais antes de capturar (estados que levam alguns segundos,
// como a porta em uso, conferida de novo depois de ListenerPortProbe::RetryMs).
// FOURCLIP_SCREENSHOT_SIZE=1366x690 captura nesse tamanho de janela (ex.: notebook de 768 px).
void scheduleScreenshotIfRequested(QQmlApplicationEngine &qml)
{
    const QString path = qEnvironmentVariable("FOURCLIP_SCREENSHOT");
    if (path.isEmpty() || qml.rootObjects().isEmpty())
        return;

    auto *window = qobject_cast<QQuickWindow *>(qml.rootObjects().constFirst());
    if (!window)
        return;

    const QStringList size = qEnvironmentVariable("FOURCLIP_SCREENSHOT_SIZE").split(QLatin1Char('x'));
    if (size.size() == 2) {
        window->setMinimumSize({});
        window->resize(size.at(0).toInt(), size.at(1).toInt());
    }

    constexpr int SettleMs = 1500; // tempo para layouts, fontes e primeiras medições
    const int delayMs = qMax(SettleMs, qEnvironmentVariableIntValue("FOURCLIP_SCREENSHOT_DELAY_MS"));
    QTimer::singleShot(delayMs, window, [window, path] {
        if (qEnvironmentVariableIsSet("FOURCLIP_SCREENSHOT_SCROLL"))
            scrollFlickables(window->contentItem(), qEnvironmentVariableIntValue("FOURCLIP_SCREENSHOT_SCROLL"));
        bool saved = window->grabWindow().save(path);
        // Outras janelas abertas (ex.: a janela de um plugin) vão para <arquivo>-2.png, -3.png...
        int extra = 1;
        for (QWindow *other : QGuiApplication::topLevelWindows()) {
            auto *quick = qobject_cast<QQuickWindow *>(other);
            if (!quick || quick == window || !quick->isVisible())
                continue;
            const QString otherPath = QString(path).replace(QStringLiteral(".png"), QStringLiteral("-%1.png").arg(++extra));
            saved = quick->grabWindow().save(otherPath) && saved;
        }
        QCoreApplication::exit(saved ? EXIT_SUCCESS : EXIT_FAILURE);
    });
}

// O motor simulado. FOURCLIP_SIMULATED_NDI=missing|incomplete finge o NDI ausente ou antigo, para
// capturar e conferir a tela de Saídas e o Adicionar input sem o NDI (nenhuma biblioteca é
// carregada: o simulado nunca abre a libndi).
std::unique_ptr<fourclip::Engine> createSimulatedEngine()
{
    auto engine = std::make_unique<fourclip::SimulatedEngine>();
    const QString ndi = qEnvironmentVariable("FOURCLIP_SIMULATED_NDI");
    if (ndi == QLatin1String("missing"))
        engine->setNdiRuntime(fourclip::RuntimeState::Missing);
    else if (ndi == QLatin1String("incomplete"))
        engine->setNdiRuntime(fourclip::RuntimeState::Incomplete);
    return engine;
}

// libobs quando o build tem FOURCLIP_WITH_LIBOBS e ela inicia; senão, o motor simulado.
// FOURCLIP_ENGINE=simulated força o simulado (útil para trabalhar só na interface).
std::unique_ptr<fourclip::Engine> createEngine(QString *error)
{
#ifdef FOURCLIP_WITH_LIBOBS
    if (qEnvironmentVariable("FOURCLIP_ENGINE") != QLatin1String("simulated")) {
        // A taxa de amostragem escolhida em Configurações › Áudio vale ao iniciar.
        const std::unique_ptr<QSettings> settings(fourclip::AppController::createSettings());
        fourclip::ObsEngine::Options options;
        options.audioSampleRate = fourclip::SampleRateController::saved(*settings);
        QString obsError;
        if (auto obs = fourclip::ObsEngine::create(&obsError, options))
            return obs;
        // O smoke test (tools/smoke-macos.sh) procura esta linha no log.
        qCWarning(lcEngine).noquote() << "A libobs não iniciou:" << obsError;
        // O motivo é uma frase completa e diz o que fazer quando há algo a fazer.
        *error = QCoreApplication::translate("main", "O 4clip abriu no modo simulado, sem câmeras nem transmissão. %1")
                     .arg(obsError);
    }
#else
    Q_UNUSED(error)
#endif
    return createSimulatedEngine();
}

// O App (e o idioma dele) só existe depois do motor, mas a mensagem de erro do motor sai
// traduzida na hora: um idioma provisório vale só enquanto o motor inicia.
std::unique_ptr<fourclip::Engine> createEngineInSavedLanguage(QString *error)
{
    const std::unique_ptr<QSettings> settings(fourclip::AppController::createSettings());
    fourclip::LanguageController language(QStringLiteral(":/i18n"), settings.get());
    language.applySaved();
    return createEngine(error);
}

// Os plugins que vêm com o 4clip; os instalados (.4clipplugin) entram depois deles e antes de
// ativar os guardados. O Placar saiu do 4clip: vai para a loja como plugin instalável.
void loadPlugins(fourclip::AppController &controller)
{
    controller.plugins()->add(std::make_unique<fourclip::meuhinario::MeuHinarioPlugin>());
    controller.plugins()->add(std::make_unique<fourclip::biblia::BibliaPlugin>());
    controller.externalPlugins()->loadInstalled();
    controller.plugins()->activateSaved();
}

} // namespace

int main(int argc, char *argv[])
{
#ifdef FOURCLIP_WITH_LIBOBS
    fourclip::ObsWindowSystem::chooseQtPlatform(); // antes do QGuiApplication
#endif
    QGuiApplication app(argc, argv);
    // Logo depois do app para ser destruído logo antes dele: se o CEF tirou o tratador de links do
    // macOS, o ~QGuiApplication não derruba o 4clip ao sair.
    const fourclip::UrlEventHandlerGuard urlEvents;
#ifdef FOURCLIP_WITH_LIBOBS
    fourclip::ObsWindowSystem::attach(); // antes de a libobs iniciar (createEngine)
#endif
    describeApplication();
    // Windows e Linux: o link fourclip:// chega como argumento. Com um 4clip já aberto, ele recebe
    // o link e este processo termina aqui, antes de criar motor ou janela.
    if (fourclip::IncomingLinks::handedOver(app.arguments()))
        return EXIT_SUCCESS;
    // Depois do teste acima: o processo que só passa o link adiante não gira os logs.
    fourclip::LogFile logFile(fourclip::LogFolder::path());
    startDiagnostics(logFile);
    logStart();
    // Antes de ler qualquer configuração: o que a 0.1.x (Airo) gravou vem para o 4clip.
    fourclip::LegacyAiroData::migrate();
    // Antes de tudo: o link que abriu o 4clip pode chegar enquanto o motor inicia.
    fourclip::IncomingLinks links(&app);

    QString engineError;
    const std::unique_ptr<fourclip::Engine> engine = createEngineInSavedLanguage(&engineError);
    fourclip::AppController controller(engine.get());
    fourclip::AppController::setInstance(&controller);
    // Idioma guardado (ou o do sistema) antes de criar qualquer texto da interface.
    controller.language()->applySaved();
    if (!engineError.isEmpty())
        controller.showError(engineError);

    // Plugins antes do primeiro projeto: os inputs deles já chegam com quem os desenhe.
    loadPlugins(controller);

    // O preset marcado para abrir ao iniciar; sem ele, um preset vazio por trás da tela de
    // presets (o QML mostra a tela quando nenhum preset foi aberto). Vazio, e não o exemplo: o
    // exemplo tem câmera e microfone no aparelho padrão, que acenderiam antes de o operador
    // escolher qualquer coisa.
    if (!controller.presets()->openAtStartup())
        controller.openProject(fourclip::BasicTemplates::empty());

    // Travadas da interface no log (com a hora), para achar o que pesa no computador da igreja.
    fourclip::UiStallWatch stallWatch;

    // Atalhos de teclado valem em todas as janelas do 4clip (principal e telão).
    fourclip::ShortcutKeyFilter shortcutKeys(controller.shortcuts());
    app.installEventFilter(&shortcutKeys);

    // O QML dos pacotes de plugin é conferido de novo a cada arquivo carregado (o processo do
    // plugin pode mexer na pasta dele). Declarado antes do motor QML, que o usa até o fim.
    fourclip::PackageQmlGuard packageQml(fourclip::ExternalPluginsController::defaultRoot());
    // Declarado depois do controlador para ser destruído antes dele.
    QQmlApplicationEngine qml;
    qml.addUrlInterceptor(&packageQml);
    controller.language()->attach(&qml);
    loadInterface(qml);
    scheduleScreenshotIfRequested(qml);
    // Só agora, com a interface pronta para trazer a janela à frente e mostrar a tela de presets.
    // fourclip://signin (botão "Abrir o 4clip" da conta) entra na conta; o resto é fourclip://open.
    links.setHandler([&controller](const QUrl &url) {
        if (!controller.license()->openSignInLink(url))
            controller.presetLink()->open(url);
    });

    return QGuiApplication::exec();
}
