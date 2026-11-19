#include "BrowserSource.h"
#include "ObsEngine.h"
#include "ObsInputScenes.h"
#include "ObsShownInputs.h"
#include "ObsSourceFactory.h"
#include "PanelServer.h"
#include "PluginInput.h"

#include <QElapsedTimer>
#include <QFile>
#include <QHostAddress>
#include <QCoreApplication>
#include <QImage>
#include <QProcess>
#include <QStandardPaths>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

#include <functional>
#include <memory>

using namespace take;

namespace {

constexpr InputId PageInput = 1;
constexpr InputId OverlayInput = 2;
constexpr InputId PluginPageInput = 3;
constexpr InputId PausedPageInput = 20;
constexpr InputId RunningPageInput = 21;
const QString HymnalPlugin = QStringLiteral("br.com.meuhinario");
const QSize PageSize(320, 180);

bool isMagenta(QColor color)
{
    return color.red() > 180 && color.green() < 80 && color.blue() > 100 && color.blue() < 200;
}

bool isLime(QColor color)
{
    return color.green() > 180 && color.red() < 80 && color.blue() < 80;
}

bool isBlue(QColor color)
{
    return color.blue() > 180 && color.red() < 80 && color.green() < 80;
}

bool isEmpty(QColor color)
{
    return color.alpha() < 30 || (color.red() < 30 && color.green() < 30 && color.blue() < 30);
}

QColor at(const QImage &image, double x, double y)
{
    return image.pixelColor(int(x * (image.width() - 1)), int(y * (image.height() - 1)));
}

QString body(const QString &style, const QString &content = {})
{
    return QStringLiteral("<html><body style=\"margin:0;%1\">%2</body></html>").arg(style, content);
}

// Servidor de uma página só em 127.0.0.1, como o servidor local de um plugin.
class OnePageServer : public QTcpServer
{
public:
    explicit OnePageServer(QByteArray html)
        : m_html(std::move(html))
    {
        connect(this, &QTcpServer::newConnection, this, [this] {
            while (QTcpSocket *socket = nextPendingConnection())
                connect(socket, &QTcpSocket::readyRead, socket, [this, socket] { answer(socket); });
        });
    }

private:
    void answer(QTcpSocket *socket)
    {
        if (!socket->peek(4096).contains("\r\n\r\n"))
            return;
        socket->readAll();
        socket->write("HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nConnection: close\r\nContent-Length: "
                      + QByteArray::number(m_html.size()) + "\r\n\r\n" + m_html);
        socket->disconnectFromHost();
    }

    QByteArray m_html;
};

} // namespace

// Input Navegador e página de plugin com a libobs e o obs-browser de verdade (o CEF do
// OBS.app, take_bundle_obs_browser), pelo ObsEngine: os pixels de uma página local chegam à
// miniatura do input, a transparência de um overlay chega à cena, "Recarregar" relê a página
// sem recriar a fonte, a página de um plugin (servidor em 127.0.0.1) troca o quadro, o
// panel.html do Meu Hinário desenha o estado mandado pelo WebSocket e o motor fecha com páginas
// abertas sem travar (o mesmo caminho de fechar o Take).
class TestObsBrowser : public QObject
{
    Q_OBJECT

private:
    static constexpr int FrameTimeoutMs = 20000;
    static constexpr int ShutdownLimitMs = 10000;
    static constexpr int StaleFrameMs = 500;

    QTemporaryDir dir;
    std::unique_ptr<ObsEngine> engine;
    std::unique_ptr<OnePageServer> server;
    std::unique_ptr<meuhinario::PanelServer> panel;
    QHash<int, QImage> frames;

    QString writePage(const QString &name, const QString &html) const
    {
        const QString path = dir.filePath(name);
        QFile file(path);
        if (file.open(QIODevice::WriteOnly | QIODevice::Truncate))
            file.write(html.toUtf8());
        return path;
    }

    static Input browserInput(InputId id, const QString &file, bool transparent)
    {
        BrowserSource page;
        page.url = QUrl::fromLocalFile(file).toString();
        page.size = PageSize;
        page.transparent = transparent;
        Input input;
        input.id = id;
        input.name = QStringLiteral("Página %1").arg(id);
        input.kind = InputKind::Browser;
        input.settings = page.toSettings();
        return input;
    }

    static Input pluginInput(InputId id, const QString &plugin = HymnalPlugin)
    {
        Input input;
        input.id = id;
        input.name = QStringLiteral("Hinário");
        input.kind = InputKind::Plugin;
        input.settings = PluginInput::settingsFor(plugin, QStringLiteral("hymnal"));
        return input;
    }

    Project project(const QString &pluginOnPageInput = HymnalPlugin) const
    {
        Project result;
        result.name = QStringLiteral("Navegador");
        result.inputs = {
            browserInput(PageInput, dir.filePath(QStringLiteral("cor.html")), false),
            browserInput(OverlayInput, dir.filePath(QStringLiteral("overlay.html")), true),
            pluginInput(PluginPageInput, pluginOnPageInput),
        };
        return result;
    }

    // Algum quadro de `key` que chegue durante `ms` satisfaz `seen` (os anteriores não contam).
    bool seenWithin(int key, int ms, const std::function<bool(const QImage &)> &seen)
    {
        frames.remove(key);
        QElapsedTimer clock;
        clock.start();
        while (clock.elapsed() < ms) {
            QTest::qWait(50);
            const QImage frame = frames.value(key);
            if (!frame.isNull() && seen(frame))
                return true;
        }
        return false;
    }

    // Processos filhos deste (os auxiliares do CEF: "tst_obsbrowser Helper (Renderer)"...). O
    // "--type=code-sign-clone-cleanup" do Chromium no macOS fica de propósito até o processo
    // principal sair, para apagar a cópia temporária do app; não conta.
    static QStringList helperProcesses()
    {
        QProcess pgrep;
        pgrep.start(QStringLiteral("/usr/bin/pgrep"),
                    {QStringLiteral("-lf"), QStringLiteral("-P"), QString::number(QCoreApplication::applicationPid())});
        pgrep.waitForFinished();
        const QString out = QString::fromUtf8(pgrep.readAllStandardOutput());
        QStringList helpers;
        for (const QString &line : out.split(QLatin1Char('\n'), Qt::SkipEmptyParts)) {
            if (line.contains(QStringLiteral("Helper")) && !line.contains(QStringLiteral("code-sign-clone-cleanup")))
                helpers.append(line);
        }
        return helpers;
    }

    QString writeFrame(const QString &name, QColor color) const
    {
        QImage image(PageSize, QImage::Format_ARGB32);
        image.fill(color);
        const QString path = dir.filePath(name);
        image.save(path);
        return path;
    }

    // O laço de eventos do Qt roda entre as leituras: no macOS ele bombeia o CEF.
    bool waitFor(int key, const std::function<bool(const QImage &)> &wanted)
    {
        QElapsedTimer clock;
        clock.start();
        while (clock.elapsed() < FrameTimeoutMs) {
            QTest::qWait(50);
            const QImage frame = frames.value(key);
            if (!frame.isNull() && wanted(frame))
                return true;
        }
        return false;
    }

    QString describe(int key) const
    {
        const QImage frame = frames.value(key);
        return frame.isNull() ? QStringLiteral("sem quadro") : at(frame, 0.5, 0.5).name(QColor::HexArgb);
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(dir.isValid());
        QString error;
        engine = ObsEngine::create(&error);
        if (!engine)
            QSKIP(qPrintable(QStringLiteral("libobs não iniciou: %1").arg(error)));
        if (!engine->supportsWebPages())
            QSKIP("obs-browser fora do pacote (TAKE_WITH_BROWSER=OFF)");
        connect(engine.get(), &Engine::thumbnailReady, this, [this](int key, const QImage &image) { frames[key] = image; });

        writePage(QStringLiteral("cor.html"), body(QStringLiteral("background:rgb(230,20,150)")));
        writePage(QStringLiteral("overlay.html"),
                  body(QStringLiteral("background:transparent"),
                       QStringLiteral("<div style=\"width:160px;height:90px;background:rgb(0,255,0)\"></div>")));
        engine->loadProject(project());
        engine->setThumbnailKeys({PageInput, OverlayInput, PluginPageInput});
    }

    void localPagePaintsTheInput()
    {
        QVERIFY2(waitFor(PageInput, [](const QImage &image) { return isMagenta(at(image, 0.5, 0.5)); }),
                 qPrintable(describe(PageInput)));
        QVERIFY(isMagenta(at(frames.value(PageInput), 0.05, 0.05)));
        QVERIFY(isMagenta(at(frames.value(PageInput), 0.95, 0.95)));
    }

    // Overlay (fundo transparente): só o quadrado verde, em cima à esquerda, aparece.
    void transparentPageKeepsTheSceneClear()
    {
        QVERIFY2(waitFor(OverlayInput, [](const QImage &image) {
                     return isLime(at(image, 0.1, 0.1)) && isEmpty(at(image, 0.8, 0.8));
                 }),
                 qPrintable(describe(OverlayInput)));
    }

    // A mesma fonte relê o arquivo (sem cache): a cor nova aparece sem refazer o input.
    void reloadReadsThePageAgain()
    {
        QVERIFY(waitFor(PageInput, [](const QImage &image) { return isMagenta(at(image, 0.5, 0.5)); }));
        writePage(QStringLiteral("cor.html"), body(QStringLiteral("background:rgb(0,255,0)")));
        engine->reloadBrowser(PageInput);
        QVERIFY2(waitFor(PageInput, [](const QImage &image) { return isLime(at(image, 0.5, 0.5)); }),
                 qPrintable(describe(PageInput)));
    }

    // WebPage do plugin: a página do servidor local cobre o quadro; vazia, a página sai.
    void pluginWebPageReplacesTheFrame()
    {
        server = std::make_unique<OnePageServer>(body(QStringLiteral("background:rgb(20,40,230)")).toUtf8());
        QVERIFY(server->listen(QHostAddress::LocalHost, 0));
        BrowserSource page;
        page.url = QStringLiteral("http://127.0.0.1:%1/panel/abc").arg(server->serverPort());
        page.size = PageSize;
        engine->setInputWebPage(PluginPageInput, page);
        QVERIFY2(waitFor(PluginPageInput, [](const QImage &image) { return isBlue(at(image, 0.5, 0.5)); }),
                 qPrintable(describe(PluginPageInput)));

        engine->setInputWebPage(PluginPageInput, {});
        QVERIFY2(waitFor(PluginPageInput, [](const QImage &image) { return isEmpty(at(image, 0.5, 0.5)); }),
                 qPrintable(describe(PluginPageInput)));
    }

    // O panel.html do Meu Hinário servido pelo PanelServer do plugin: o estado chega pelo
    // WebSocket e a página pinta o fundo pedido (letra oculta: só o fundo).
    void meuHinarioPanelDrawsTheState()
    {
        panel = std::make_unique<meuhinario::PanelServer>();
        BrowserSource page;
        page.url = panel->pageUrl(PluginPageInput).toString();
        page.size = PageSize;
        QVERIFY(!page.url.isEmpty());
        panel->publish(PluginPageInput, {{QStringLiteral("type"), QStringLiteral("state")},
                                         {QStringLiteral("text"), QString()},
                                         {QStringLiteral("hidden"), true},
                                         {QStringLiteral("style"), QStringLiteral("full")},
                                         {QStringLiteral("background"), QStringLiteral("#1428e6")}});
        engine->setInputWebPage(PluginPageInput, page);
        QVERIFY2(waitFor(PluginPageInput, [](const QImage &image) { return isBlue(at(image, 0.5, 0.5)); }),
                 qPrintable(describe(PluginPageInput)));
    }

    // Sem a página (plugin desativado), o quadro que o plugin mandou volta a aparecer.
    void clearedPageShowsTheFrameUnderneath()
    {
        engine->setInputFrame(PluginPageInput, writeFrame(QStringLiteral("quadro.png"), QColor(0, 255, 0)));
        QVERIFY2(waitFor(PluginPageInput, [](const QImage &image) { return isBlue(at(image, 0.5, 0.5)); }),
                 qPrintable(describe(PluginPageInput)));
        engine->setInputWebPage(PluginPageInput, {});
        QVERIFY2(waitFor(PluginPageInput, [](const QImage &image) { return isLime(at(image, 0.5, 0.5)); }),
                 qPrintable(describe(PluginPageInput)));
    }

    // Outro preset com o mesmo id para outro plugin: a página e o quadro do Meu Hinário não
    // passam para o input dele. Falhava antes: o rebuild reaplicava a página lembrada pelo id.
    void pageStaysWithItsPluginAcrossPresets()
    {
        BrowserSource page;
        page.url = panel->pageUrl(PluginPageInput).toString();
        page.size = PageSize;
        engine->setInputWebPage(PluginPageInput, page);
        QVERIFY(waitFor(PluginPageInput, [](const QImage &image) { return isBlue(at(image, 0.5, 0.5)); }));

        engine->loadProject(project(QStringLiteral("br.com.outro")));
        QTest::qWait(StaleFrameMs); // a miniatura lê o quadro do ciclo anterior (ainda o antigo)
        const auto fromHymnal = [](const QImage &image) {
            return isBlue(at(image, 0.5, 0.5)) || isLime(at(image, 0.5, 0.5));
        };
        QVERIFY2(!seenWithin(PluginPageInput, 4000, fromHymnal), qPrintable(describe(PluginPageInput)));
        engine->loadProject(project());
    }

    // "showing" só nas cenas que o Take mostra; a página que pausa fora do ar conta só no
    // preview, não na grade (miniaturas e displays de um input).
    void onlyShownScenesAreShowing()
    {
        Input paused = browserInput(PausedPageInput, dir.filePath(QStringLiteral("cor.html")), false);
        BrowserSource settings = BrowserSource::fromSettings(paused.settings);
        settings.stopOffAir = true;
        paused.settings = settings.toSettings();
        const Input running = browserInput(RunningPageInput, dir.filePath(QStringLiteral("cor.html")), false);
        const ObsSourceFactory factory;
        const VideoFormat format;
        ObsInputScenes scenes;
        scenes.add(paused, factory, format);
        scenes.add(running, factory, format);
        ObsShownInputs shown;
        QVERIFY(!obs_source_showing(scenes.sceneSource(RunningPageInput)));

        shown.show({NoInput, {PausedPageInput, RunningPageInput}}, scenes);
        QVERIFY(obs_source_showing(scenes.sceneSource(RunningPageInput)));
        QVERIFY(!obs_source_showing(scenes.sceneSource(PausedPageInput)));

        shown.show({PausedPageInput, {}}, scenes);
        QVERIFY(obs_source_showing(scenes.sceneSource(PausedPageInput)));
        QVERIFY(!obs_source_showing(scenes.sceneSource(RunningPageInput)));

        shown.clear();
        QVERIFY(!obs_source_showing(scenes.sceneSource(PausedPageInput)));
        scenes.clear();
    }

    // Fechar o Take com páginas abertas, uma no program e outra num overlay (fontes ativas
    // durante o obs_shutdown): o ObsEngine solta as cenas e o obs_shutdown descarrega o
    // obs-browser, que encerra o CEF (CefShutdown). Não pode travar nem deixar auxiliar vivo.
    void closingWithOpenPagesDoesNotHang()
    {
        engine->setProgramSource(PageInput);
        engine->setOverlay(0, OverlayInput);
        engine->setPreviewSource(PluginPageInput);
        QVERIFY(waitFor(PageInput, [](const QImage &image) { return !isEmpty(at(image, 0.5, 0.5)); }));
        QVERIFY2(!helperProcesses().isEmpty(), "o CEF deveria ter auxiliares rodando");

        QElapsedTimer clock;
        clock.start();
        engine.reset();
        QVERIFY2(clock.elapsed() < ShutdownLimitMs, qPrintable(QStringLiteral("%1 ms").arg(clock.elapsed())));
        QTRY_VERIFY2_WITH_TIMEOUT(helperProcesses().isEmpty(), qPrintable(helperProcesses().join(QStringLiteral("; "))),
                                  ShutdownLimitMs);
    }

    void cleanupTestCase()
    {
        engine.reset();
        server.reset();
        panel.reset();
    }
};

QTEST_MAIN(TestObsBrowser)
#include "tst_obsbrowser.moc"
