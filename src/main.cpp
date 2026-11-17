#include "AppController.h"
#include "DemoProject.h"
#include "SimulatedEngine.h"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QLocale>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>
#include <QTranslator>
#include <QtQml/qqmlextensionplugin.h>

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

} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    describeApplication();

    QTranslator translator;
    installTranslation(translator);

    // Etapa 1: motor simulado. Na etapa 2 o ObsEngine (libobs) entra aqui,
    // escolhido por opção de build, sem mudar mais nada.
    take::SimulatedEngine engine;
    take::AppController controller(&engine);
    take::AppController::setInstance(&controller);

    // Etapa 4: abrir o último preset (.take) em vez do projeto de exemplo.
    controller.openProject(take::makeDemoProject());

    // Declarado depois do controlador para ser destruído antes dele.
    QQmlApplicationEngine qml;
    loadInterface(qml);
    scheduleScreenshotIfRequested(qml);

    return QGuiApplication::exec();
}
