#include "AppController.h"
#include "BibliaPlugin.h"
#include "DemoProject.h"
#include "ExternalPluginsController.h"
#include "IncomingLinks.h"
#include "LanguageController.h"
#include "LegacyPluginDefaults.h"
#include "Logging.h"
#include "MeuHinarioPlugin.h"
#include "PackageQmlGuard.h"
#include "PlacarPlugin.h"
#include "PluginRegistry.h"
#include "PresetLinkController.h"
#include "PresetsController.h"
#include "SampleRateController.h"
#include "ShortcutKeyFilter.h"
#include "SimulatedEngine.h"

#ifdef AIRO_WITH_LIBOBS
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
#include <QTimer>
#include <QtQml/qqmlextensionplugin.h>

#include <memory>

// A interface e os tipos C++ vivem no módulo QML estático AiroUi.
Q_IMPORT_QML_PLUGIN(AiroUiPlugin)
// Plugins que vêm com o Airo (QML deles em módulos próprios).
Q_IMPORT_QML_PLUGIN(AiroMeuHinarioPlugin)
Q_IMPORT_QML_PLUGIN(AiroBibliaPlugin)
Q_IMPORT_QML_PLUGIN(AiroPlacarPlugin)

namespace {

void describeApplication()
{
    QGuiApplication::setApplicationName(QStringLiteral("Airo"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("Airo"));
    QGuiApplication::setOrganizationName(QStringLiteral("Airo"));
    QGuiApplication::setApplicationVersion(QStringLiteral(AIRO_VERSION));

    // Estilo "Basic": todos os controles são desenhados com o tema do Airo.
    QQuickStyle::setStyle(QStringLiteral("Basic"));

#ifndef Q_OS_MACOS
    // Ícone da janela e da barra de tarefas. No macOS o ícone vem do bundle (Airo.icns).
    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/branding/airo-icon.png")));
    // Liga a janela ao atalho io.airo.studio.desktop (ícone no Wayland).
    QGuiApplication::setDesktopFileName(QStringLiteral("io.airo.studio"));
#endif
}

// Linha de início do log. Tem acento de propósito: o smoke test do Windows confere por ela que o
// log sai em UTF-8 (manifesto com activeCodePage, resources/Airo.manifest).
void logStart()
{
    qCInfo(lcApp).noquote() << QStringLiteral("Airo %1: sessão iniciada").arg(QCoreApplication::applicationVersion());
}

void loadInterface(QQmlApplicationEngine &qml)
{
    QObject::connect(
        &qml, &QQmlApplicationEngine::objectCreationFailed, QCoreApplication::instance(),
        [] { QCoreApplication::exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    qml.loadFromModule("AiroUi", "Main");
}

// Ferramenta de desenvolvimento: rola as áreas roláveis visíveis (páginas das Configurações) até
// `offset` px, para capturar o fim de uma página maior que a janela (AIRO_SCREENSHOT_SCROLL).
void scrollFlickables(QQuickItem *item, qreal offset)
{
    for (QQuickItem *child : item->childItems()) {
        const qreal room = child->property("contentHeight").toReal() - child->height();
        if (child->isVisible() && child->inherits("QQuickFlickable") && room > 1)
            child->setProperty("contentY", qMin(offset, room));
        scrollFlickables(child, offset);
    }
}

// Ferramenta de desenvolvimento: com AIRO_SCREENSHOT=arquivo.png, salva a janela principal
// e fecha. Serve para comparar com o mockup e para checagens visuais automáticas.
// AIRO_SCREENSHOT_DELAY_MS espera mais antes de capturar (estados que levam alguns segundos,
// como a porta em uso, conferida de novo depois de ListenerPortProbe::RetryMs).
void scheduleScreenshotIfRequested(QQmlApplicationEngine &qml)
{
    const QString path = qEnvironmentVariable("AIRO_SCREENSHOT");
    if (path.isEmpty() || qml.rootObjects().isEmpty())
        return;

    auto *window = qobject_cast<QQuickWindow *>(qml.rootObjects().constFirst());
    if (!window)
        return;

    constexpr int SettleMs = 1500; // tempo para layouts, fontes e primeiras medições
    const int delayMs = qMax(SettleMs, qEnvironmentVariableIntValue("AIRO_SCREENSHOT_DELAY_MS"));
    QTimer::singleShot(delayMs, window, [window, path] {
        if (qEnvironmentVariableIsSet("AIRO_SCREENSHOT_SCROLL"))
            scrollFlickables(window->contentItem(), qEnvironmentVariableIntValue("AIRO_SCREENSHOT_SCROLL"));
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

// O motor simulado. AIRO_SIMULATED_NDI=missing|incomplete finge o NDI ausente ou antigo, para
// capturar e conferir a tela de Saídas e o Adicionar input sem o NDI (nenhuma biblioteca é
// carregada: o simulado nunca abre a libndi).
std::unique_ptr<airo::Engine> createSimulatedEngine()
{
    auto engine = std::make_unique<airo::SimulatedEngine>();
    const QString ndi = qEnvironmentVariable("AIRO_SIMULATED_NDI");
    if (ndi == QLatin1String("missing"))
        engine->setNdiRuntime(airo::RuntimeState::Missing);
    else if (ndi == QLatin1String("incomplete"))
        engine->setNdiRuntime(airo::RuntimeState::Incomplete);
    return engine;
}

// libobs quando o build tem AIRO_WITH_LIBOBS e ela inicia; senão, o motor simulado.
// AIRO_ENGINE=simulated força o simulado (útil para trabalhar só na interface).
std::unique_ptr<airo::Engine> createEngine(QString *error)
{
#ifdef AIRO_WITH_LIBOBS
    if (qEnvironmentVariable("AIRO_ENGINE") != QLatin1String("simulated")) {
        // A taxa de amostragem escolhida em Configurações › Áudio vale ao iniciar.
        const std::unique_ptr<QSettings> settings(airo::AppController::createSettings());
        airo::ObsEngine::Options options;
        options.audioSampleRate = airo::SampleRateController::saved(*settings);
        QString obsError;
        if (auto obs = airo::ObsEngine::create(&obsError, options))
            return obs;
        // O smoke test (tools/smoke-macos.sh) procura esta linha no log.
        qCWarning(lcEngine).noquote() << "A libobs não iniciou:" << obsError;
        // O motivo é uma frase completa e diz o que fazer quando há algo a fazer.
        *error = QCoreApplication::translate("main", "O Airo abriu no modo simulado, sem câmeras nem transmissão. %1")
                     .arg(obsError);
    }
#else
    Q_UNUSED(error)
#endif
    return createSimulatedEngine();
}

// O App (e o idioma dele) só existe depois do motor, mas a mensagem de erro do motor sai
// traduzida na hora: um idioma provisório vale só enquanto o motor inicia.
std::unique_ptr<airo::Engine> createEngineInSavedLanguage(QString *error)
{
    const std::unique_ptr<QSettings> settings(airo::AppController::createSettings());
    airo::LanguageController language(QStringLiteral(":/i18n"), settings.get());
    language.applySaved();
    return createEngine(error);
}

// Os plugins que vêm com o Airo; os instalados (.airoplugin) entram depois deles e antes de
// ativar os guardados.
void loadPlugins(airo::AppController &controller)
{
    controller.plugins()->add(std::make_unique<airo::meuhinario::MeuHinarioPlugin>());
    controller.plugins()->add(std::make_unique<airo::biblia::BibliaPlugin>());
    // Todos começam desligados; quem já usava o Airo continua com o Placar como estava.
    controller.plugins()->add(std::make_unique<airo::placar::PlacarPlugin>());
    controller.externalPlugins()->loadInstalled();
    {
        const std::unique_ptr<QSettings> settings(airo::AppController::createSettings());
        airo::LegacyPluginDefaults::keepPlacarActive(*settings);
    }
    controller.plugins()->activateSaved();
}

} // namespace

int main(int argc, char *argv[])
{
#ifdef AIRO_WITH_LIBOBS
    airo::ObsWindowSystem::chooseQtPlatform(); // antes do QGuiApplication
#endif
    QGuiApplication app(argc, argv);
#ifdef AIRO_WITH_LIBOBS
    airo::ObsWindowSystem::attach(); // antes de a libobs iniciar (createEngine)
#endif
    describeApplication();
    // Windows e Linux: o link airo:// chega como argumento. Com um Airo já aberto, ele recebe
    // o link e este processo termina aqui, antes de criar motor ou janela.
    if (airo::IncomingLinks::handedOver(app.arguments()))
        return EXIT_SUCCESS;
    logStart();
    // Antes de tudo: o link que abriu o Airo pode chegar enquanto o motor inicia.
    airo::IncomingLinks links(&app);

    QString engineError;
    const std::unique_ptr<airo::Engine> engine = createEngineInSavedLanguage(&engineError);
    airo::AppController controller(engine.get());
    airo::AppController::setInstance(&controller);
    // Idioma guardado (ou o do sistema) antes de criar qualquer texto da interface.
    controller.language()->applySaved();
    if (!engineError.isEmpty())
        controller.showError(engineError);

    // Plugins antes do primeiro projeto: os inputs deles já chegam com quem os desenhe.
    loadPlugins(controller);

    // O preset marcado para abrir ao iniciar; sem ele, o projeto de exemplo por trás da
    // tela de presets (o QML mostra a tela quando nenhum preset foi aberto).
    if (!controller.presets()->openAtStartup())
        controller.openProject(airo::makeDemoProject());

    // Atalhos de teclado valem em todas as janelas do Airo (principal e telão).
    airo::ShortcutKeyFilter shortcutKeys(controller.shortcuts());
    app.installEventFilter(&shortcutKeys);

    // O QML dos pacotes de plugin é conferido de novo a cada arquivo carregado (o processo do
    // plugin pode mexer na pasta dele). Declarado antes do motor QML, que o usa até o fim.
    airo::PackageQmlGuard packageQml(airo::ExternalPluginsController::defaultRoot());
    // Declarado depois do controlador para ser destruído antes dele.
    QQmlApplicationEngine qml;
    qml.addUrlInterceptor(&packageQml);
    controller.language()->attach(&qml);
    loadInterface(qml);
    scheduleScreenshotIfRequested(qml);
    // Só agora, com a interface pronta para trazer a janela à frente e mostrar a tela de presets.
    links.setHandler([&controller](const QUrl &url) { controller.presetLink()->open(url); });

    return QGuiApplication::exec();
}
