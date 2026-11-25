// Medida manual do custo das páginas do input Navegador (fora do ctest; alvo
// bench_obsbrowserload, só no build com a libobs e o obs-browser). Abre N páginas no ObsEngine,
// como num preset, e fica aberto pelos segundos pedidos para um script medir este processo e os
// auxiliares do CEF com ps/top. Saída: "PRONTO <pid>" quando as páginas foram pedidas.
//
//   bench_obsbrowserload <página.html> <N> <modo> <segundos>
//
// Modos (o que o 4clip faria com as páginas):
//   grade    miniaturas pedidas (cartões visíveis na grade): as páginas ficam "showing" e desenham
//   fora     nenhuma miniatura nem preview (outra aba da grade): as páginas não ficam "showing"
//   pausada  como "grade", com "Pausar quando fora do ar": o obs-browser fecha as páginas
//   ar       a primeira página no program, as outras como "fora"

#include "BrowserSource.h"
#include "ObsEngine.h"

#include <QGuiApplication>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>

#include <cstdio>
#include <memory>

using namespace fourclip;

namespace {

constexpr InputId TitleInput = 1;
constexpr InputId FirstPageInput = 10;
constexpr int Arguments = 5;

struct Request
{
    QString pageFile;
    int pages = 0;
    QString mode;
    int seconds = 0;
};

Input pageInput(InputId id, const Request &request)
{
    BrowserSource page;
    page.url = QUrl::fromLocalFile(request.pageFile).toString();
    page.stopOffAir = request.mode == QLatin1String("pausada");
    Input input;
    input.id = id;
    input.name = QStringLiteral("Página %1").arg(id);
    input.kind = InputKind::Browser;
    input.settings = page.toSettings();
    return input;
}

Project projectFor(const Request &request)
{
    Project project;
    project.name = QStringLiteral("Carga do Navegador");
    Input title;
    title.id = TitleInput;
    title.name = QStringLiteral("Título");
    title.kind = InputKind::Title;
    project.inputs.append(title);
    for (int i = 0; i < request.pages; ++i)
        project.inputs.append(pageInput(FirstPageInput + i, request));
    return project;
}

QList<int> pageKeys(const Request &request)
{
    QList<int> keys;
    for (int i = 0; i < request.pages; ++i)
        keys.append(FirstPageInput + i);
    return keys;
}

void show(Engine &engine, const Request &request)
{
    const bool onAir = request.mode == QLatin1String("ar") && request.pages > 0;
    engine.setProgramSource(onAir ? FirstPageInput : TitleInput);
    engine.setPreviewSource(TitleInput);
    const bool inGrid = request.mode == QLatin1String("grade") || request.mode == QLatin1String("pausada");
    engine.setThumbnailKeys(inGrid ? pageKeys(request) : QList<int>{});
}

} // namespace

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);
    const QStringList args = app.arguments();
    if (args.size() != Arguments) {
        std::fprintf(stderr, "uso: bench_obsbrowserload <página.html> <N> <grade|fora|pausada|ar> <segundos>\n");
        return EXIT_FAILURE;
    }
    const Request request{args.at(1), args.at(2).toInt(), args.at(3), args.at(4).toInt()};

    QString error;
    const std::unique_ptr<ObsEngine> engine = ObsEngine::create(&error);
    if (!engine || !engine->supportsWebPages()) {
        std::fprintf(stderr, "sem libobs ou obs-browser: %s\n", qPrintable(error));
        return EXIT_FAILURE;
    }
    engine->loadProject(projectFor(request));
    show(*engine, request);
    std::printf("PRONTO %lld\n", QCoreApplication::applicationPid());
    std::fflush(stdout);
    QTimer::singleShot(request.seconds * 1000, &app, &QCoreApplication::quit);
    return QGuiApplication::exec();
}
