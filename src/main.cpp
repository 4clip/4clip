#include "AppController.h"
#include "DemoProject.h"
#include "SimulatedEngine.h"

#ifdef TAKE_WITH_LIBOBS
#include "ObsEngine.h"
#endif

#include <QCoreApplication>
#include <QGuiApplication>
#include <QLocale>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>
#include <QTranslator>
#include <QtQml/qqmlextensionplugin.h>

#include <memory>

// A interface e os tipos C++ vivem no módulo QML estático TakeUi.
Q_IMPORT_QML_PLUGIN(TakeUiPlugin)

namespace {

void describeApplication()
{
    QGuiApplication::setApplicationName(QStringLiteral("Take"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("Take"));
    QGuiApplication::setOrganizationName(QStringLiteral("Take"));
    QGuiApplication::setApplicationVersion(QStringLiteral(TAKE_VERSION));

    // Estilo "Basic": todos os controles são desenhados com o tema do Take.
    QQuickStyle::setStyle(QStringLiteral("Basic"));
}

// Carrega a tradução do idioma do sistema, se existir (o texto-fonte já é pt_BR).
void installTranslation(QTranslator &translator)
{
    if (translator.load(QLocale(), QStringLiteral("take"), QStringLiteral("_"), QStringLiteral(":/i18n")))
        QCoreApplication::installTranslator(&translator);
}

void loadInterface(QQmlApplicationEngine &qml)
{
    QObject::connect(
        &qml, &QQmlApplicationEngine::objectCreationFailed, QCoreApplication::instance(),
        [] { QCoreApplication::exit(EXIT_FAILURE); }, Qt::QueuedConnection);
    qml.loadFromModule("TakeUi", "Main");
}

// Ferramenta de desenvolvimento: com TAKE_SCREENSHOT=arquivo.png, salva a janela principal
// e fecha. Serve para comparar com o mockup e para checagens visuais automáticas.
void scheduleScreenshotIfRequested(QQmlApplicationEngine &qml)
{
    const QString path = qEnvironmentVariable("TAKE_SCREENSHOT");
    if (path.isEmpty() || qml.rootObjects().isEmpty())
        return;

    auto *window = qobject_cast<QQuickWindow *>(qml.rootObjects().constFirst());
    if (!window)
        return;

    constexpr int SettleMs = 1500; // tempo para layouts, fontes e primeiras medições
    QTimer::singleShot(SettleMs, window, [window, path] {
        const bool saved = window->grabWindow().save(path);
        QCoreApplication::exit(saved ? EXIT_SUCCESS : EXIT_FAILURE);
    });
}

// libobs quando o build tem TAKE_WITH_LIBOBS e ela inicia; senão, o motor simulado.
// TAKE_ENGINE=simulated força o simulado (útil para trabalhar só na interface).
std::unique_ptr<take::Engine> createEngine(QString *error)
{
#ifdef TAKE_WITH_LIBOBS
    if (qEnvironmentVariable("TAKE_ENGINE") != QLatin1String("simulated")) {
        QString obsError;
        if (auto obs = take::ObsEngine::create(&obsError))
            return obs;
        *error = QCoreApplication::translate("main", "A libobs não iniciou (%1). O Take abriu com o motor simulado.")
                     .arg(obsError);
    }
#else
    Q_UNUSED(error)
#endif
    return std::make_unique<take::SimulatedEngine>();
}

} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    describeApplication();

    QTranslator translator;
    installTranslation(translator);

    QString engineError;
    const std::unique_ptr<take::Engine> engine = createEngine(&engineError);
    take::AppController controller(engine.get());
    take::AppController::setInstance(&controller);
    if (!engineError.isEmpty())
        controller.showError(engineError);

    // Etapa 4: abrir o último preset (.take) em vez do projeto de exemplo.
    controller.openProject(take::makeDemoProject());

    // Declarado depois do controlador para ser destruído antes dele.
    QQmlApplicationEngine qml;
    loadInterface(qml);
    scheduleScreenshotIfRequested(qml);

    return QGuiApplication::exec();
}
