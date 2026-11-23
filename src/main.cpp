#include "AppController.h"
#include "BibliaPlugin.h"
#include "DemoProject.h"
#include "ExternalPluginsController.h"
#include "IncomingLinks.h"
#include "LanguageController.h"
#include "MeuHinarioPlugin.h"
#include "PackageQmlGuard.h"
#include "PlacarPlugin.h"
#include "PluginRegistry.h"
#include "PresetLinkController.h"
#include "PresetsController.h"
#include "SampleRateController.h"
#include "ShortcutKeyFilter.h"
#include "SimulatedEngine.h"

#ifdef TAKE_WITH_LIBOBS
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

// A interface e os tipos C++ vivem no módulo QML estático TakeUi.
Q_IMPORT_QML_PLUGIN(TakeUiPlugin)
// Plugins que vêm com o Take (QML deles em módulos próprios).
Q_IMPORT_QML_PLUGIN(TakeMeuHinarioPlugin)
Q_IMPORT_QML_PLUGIN(TakeBibliaPlugin)
Q_IMPORT_QML_PLUGIN(TakePlacarPlugin)

namespace {

void describeApplication()
{
    QGuiApplication::setApplicationName(QStringLiteral("Take"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("Take"));
    QGuiApplication::setOrganizationName(QStringLiteral("Take"));
    QGuiApplication::setApplicationVersion(QStringLiteral(TAKE_VERSION));

    // Estilo "Basic": todos os controles são desenhados com o tema do Take.
    QQuickStyle::setStyle(QStringLiteral("Basic"));

#ifndef Q_OS_MACOS
    // Ícone da janela e da barra de tarefas. No macOS o ícone vem do bundle (Take.icns).
    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/branding/take-icon.png")));
    // Liga a janela ao atalho app.take.studio.desktop (ícone no Wayland).
    QGuiApplication::setDesktopFileName(QStringLiteral("app.take.studio"));
#endif
}

void loadInterface(QQmlApplicationEngine &qml)
{
    QObject::connect(
        &qml, &QQmlApplicationEngine::objectCreationFailed, QCoreApplication::instance(),
        [] { QCoreApplication::exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    qml.loadFromModule("TakeUi", "Main");
}

// Ferramenta de desenvolvimento: rola as áreas roláveis visíveis (páginas das Configurações) até
// `offset` px, para capturar o fim de uma página maior que a janela (TAKE_SCREENSHOT_SCROLL).
void scrollFlickables(QQuickItem *item, qreal offset)
{
    for (QQuickItem *child : item->childItems()) {
        const qreal room = child->property("contentHeight").toReal() - child->height();
        if (child->isVisible() && child->inherits("QQuickFlickable") && room > 1)
            child->setProperty("contentY", qMin(offset, room));
        scrollFlickables(child, offset);
    }
}

// Ferramenta de desenvolvimento: com TAKE_SCREENSHOT=arquivo.png, salva a janela principal
// e fecha. Serve para comparar com o mockup e para checagens visuais automáticas.
// TAKE_SCREENSHOT_DELAY_MS espera mais antes de capturar (estados que levam alguns segundos,
// como a porta em uso, conferida de novo depois de ListenerPortProbe::RetryMs).
void scheduleScreenshotIfRequested(QQmlApplicationEngine &qml)
{
    const QString path = qEnvironmentVariable("TAKE_SCREENSHOT");
    if (path.isEmpty() || qml.rootObjects().isEmpty())
        return;

    auto *window = qobject_cast<QQuickWindow *>(qml.rootObjects().constFirst());
    if (!window)
        return;

    constexpr int SettleMs = 1500; // tempo para layouts, fontes e primeiras medições
    const int delayMs = qMax(SettleMs, qEnvironmentVariableIntValue("TAKE_SCREENSHOT_DELAY_MS"));
    QTimer::singleShot(delayMs, window, [window, path] {
        if (qEnvironmentVariableIsSet("TAKE_SCREENSHOT_SCROLL"))
            scrollFlickables(window->contentItem(), qEnvironmentVariableIntValue("TAKE_SCREENSHOT_SCROLL"));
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

// O motor simulado. TAKE_SIMULATED_NDI=missing|incomplete finge o NDI ausente ou antigo, para
// capturar e conferir a tela de Saídas e o Adicionar input sem o NDI (nenhuma biblioteca é
// carregada: o simulado nunca abre a libndi).
std::unique_ptr<take::Engine> createSimulatedEngine()
{
    auto engine = std::make_unique<take::SimulatedEngine>();
    const QString ndi = qEnvironmentVariable("TAKE_SIMULATED_NDI");
    if (ndi == QLatin1String("missing"))
        engine->setNdiRuntime(take::RuntimeState::Missing);
    else if (ndi == QLatin1String("incomplete"))
        engine->setNdiRuntime(take::RuntimeState::Incomplete);
    return engine;
}

// libobs quando o build tem TAKE_WITH_LIBOBS e ela inicia; senão, o motor simulado.
// TAKE_ENGINE=simulated força o simulado (útil para trabalhar só na interface).
std::unique_ptr<take::Engine> createEngine(QString *error)
{
#ifdef TAKE_WITH_LIBOBS
    if (qEnvironmentVariable("TAKE_ENGINE") != QLatin1String("simulated")) {
        // A taxa de amostragem escolhida em Configurações › Áudio vale ao iniciar.
        const std::unique_ptr<QSettings> settings(take::AppController::createSettings());
        take::ObsEngine::Options options;
        options.audioSampleRate = take::SampleRateController::saved(*settings);
        QString obsError;
        if (auto obs = take::ObsEngine::create(&obsError, options))
            return obs;
        *error = QCoreApplication::translate("main", "A libobs não iniciou (%1). O Take abriu com o motor simulado.")
                     .arg(obsError);
    }
#else
    Q_UNUSED(error)
#endif
    return createSimulatedEngine();
}

// Os plugins que vêm com o Take; os instalados (.takeplugin) entram depois deles e antes de
// ativar os guardados.
void loadPlugins(take::AppController &controller)
{
    controller.plugins()->add(std::make_unique<take::meuhinario::MeuHinarioPlugin>());
    controller.plugins()->add(std::make_unique<take::biblia::BibliaPlugin>());
    // O Placar começa ativo (FirstRun::Active): o modelo "Evento esportivo" conta com ele.
    controller.plugins()->add(std::make_unique<take::placar::PlacarPlugin>(),
                              {take::PluginRegistry::Origin::Builtin, {}, take::PluginRegistry::FirstRun::Active});
    controller.externalPlugins()->loadInstalled();
    controller.plugins()->activateSaved();
}

} // namespace

int main(int argc, char *argv[])
{
#ifdef TAKE_WITH_LIBOBS
    take::ObsWindowSystem::chooseQtPlatform(); // antes do QGuiApplication
#endif
    QGuiApplication app(argc, argv);
#ifdef TAKE_WITH_LIBOBS
    take::ObsWindowSystem::attach(); // antes de a libobs iniciar (createEngine)
#endif
    describeApplication();
    // Windows e Linux: o link take:// chega como argumento. Com um Take já aberto, ele recebe
    // o link e este processo termina aqui, antes de criar motor ou janela.
    if (take::IncomingLinks::handedOver(app.arguments()))
        return EXIT_SUCCESS;
    // Antes de tudo: o link que abriu o Take pode chegar enquanto o motor inicia.
    take::IncomingLinks links(&app);

    QString engineError;
    const std::unique_ptr<take::Engine> engine = createEngine(&engineError);
    take::AppController controller(engine.get());
    take::AppController::setInstance(&controller);
    // Idioma guardado (ou o do sistema) antes de criar qualquer texto da interface.
    controller.language()->applySaved();
    if (!engineError.isEmpty())
        controller.showError(engineError);

    // Plugins antes do primeiro projeto: os inputs deles já chegam com quem os desenhe.
    loadPlugins(controller);

    // O preset marcado para abrir ao iniciar; sem ele, o projeto de exemplo por trás da
    // tela de presets (o QML mostra a tela quando nenhum preset foi aberto).
    if (!controller.presets()->openAtStartup())
        controller.openProject(take::makeDemoProject());

    // Atalhos de teclado valem em todas as janelas do Take (principal e telão).
    take::ShortcutKeyFilter shortcutKeys(controller.shortcuts());
    app.installEventFilter(&shortcutKeys);

    // O QML dos pacotes de plugin é conferido de novo a cada arquivo carregado (o processo do
    // plugin pode mexer na pasta dele). Declarado antes do motor QML, que o usa até o fim.
    take::PackageQmlGuard packageQml(take::ExternalPluginsController::defaultRoot());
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
