#include "FakeEngine.h"
#include "InputModel.h"
#include "PluginContext.h"
#include "PluginInput.h"
#include "PluginOutputs.h"

#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

namespace {

const QString PluginId = QStringLiteral("br.com.exemplo");
const QString LocalPage = QStringLiteral("http://127.0.0.1:41234/panel/abc");

Input pluginInput(InputId id, const QString &plugin)
{
    Input input;
    input.id = id;
    input.name = QStringLiteral("Letra %1").arg(id);
    input.kind = InputKind::Plugin;
    input.settings = PluginInput::settingsFor(plugin, QStringLiteral("hymnal"));
    return input;
}

plugin::WebPage page(const QString &url)
{
    return {QUrl(url), QSize(1920, 1080), true};
}

} // namespace

// Página web de plugin (WebPage do PluginHost, a fonte web local do panel.html): o host só
// aceita o servidor local do próprio plugin (127.0.0.1 com porta, permissão "localServer"),
// só nos inputs dele e com motor que desenha páginas; desativar volta os inputs ao quadro.
class TestPluginWebPages : public QObject
{
    Q_OBJECT

private:
    FakeEngine engine;
    InputModel inputs;

    std::unique_ptr<PluginContext> context(const QStringList &permissions = {QStringLiteral("localServer")})
    {
        PluginContext::Services services;
        services.inputs = &inputs;
        services.engine = &engine;
        auto result = std::make_unique<PluginContext>(PluginId, services);
        result->setPermissions(permissions);
        return result;
    }

private slots:
    void init()
    {
        engine.webPages.clear();
        engine.webPagesSupported = true;
        engine.frameImages.clear();
        engine.frameImagesSupported = true;
        inputs.setInputs({pluginInput(1, PluginId), pluginInput(2, QStringLiteral("outro.plugin"))});
    }

    void localPageReachesTheEngine()
    {
        const auto host = context();
        QVERIFY(host->showsWebPages());
        QVERIFY(host->setInputWebPage(1, page(LocalPage)));
        QCOMPARE(engine.webPages.value(1).url, LocalPage);
        QCOMPARE(engine.webPages.value(1).size, QSize(1920, 1080));
        QVERIFY(engine.webPages.value(1).transparent);
    }

    void refusesWhatIsNotItsLocalServer_data()
    {
        QTest::addColumn<int>("input");
        QTest::addColumn<QString>("url");
        QTest::addColumn<bool>("permission");
        QTest::newRow("internet") << 1 << "https://example.com/panel" << true;
        QTest::newRow("outra interface") << 1 << "http://192.168.0.10:41234/panel" << true;
        QTest::newRow("sem porta") << 1 << "http://127.0.0.1/panel" << true;
        QTest::newRow("arquivo") << 1 << "file:///tmp/panel.html" << true;
        QTest::newRow("sem localServer") << 1 << LocalPage << false;
        QTest::newRow("input de outro plugin") << 2 << LocalPage << true;
        QTest::newRow("input que não existe") << 9 << LocalPage << true;
    }

    void refusesWhatIsNotItsLocalServer()
    {
        QFETCH(int, input);
        QFETCH(QString, url);
        QFETCH(bool, permission);
        const auto host = context(permission ? QStringList{QStringLiteral("localServer")} : QStringList{});
        QVERIFY(!host->setInputWebPage(input, page(url)));
        QVERIFY(engine.webPages.isEmpty());
    }

    // A posição do input do plugin (barra sob os monitores) só vale nos inputs dele.
    void positionGoesOnlyToItsOwnInputs()
    {
        const auto host = context();
        host->setInputPosition(1, 2, 17);
        host->setInputPosition(2, 4, 9);
        const auto count = [this](InputId id) {
            return inputs.data(inputs.index(inputs.rowOf(id)), InputModel::SequenceCountRole).toInt();
        };
        QCOMPARE(count(1), 17);
        QCOMPARE(count(2), 0);
        host->setInputPosition(1, -1, 0);
        QCOMPARE(count(1), 0);
    }

    void engineWithoutWebPagesKeepsTheFrames()
    {
        engine.webPagesSupported = false;
        const auto host = context();
        QVERIFY(!host->showsWebPages());
        QVERIFY(!host->setInputWebPage(1, page(LocalPage)));
        QVERIFY(engine.webPages.isEmpty());
    }

    void emptyPageAndDeactivationGoBackToTheFrame()
    {
        const auto host = context();
        QVERIFY(host->setInputWebPage(1, page(LocalPage)));
        QVERIFY(host->setInputWebPage(1, page({})));
        QVERIFY(engine.webPages.value(1).isEmpty());

        QVERIFY(host->setInputWebPage(1, page(LocalPage)));
        host->clearRegistrations();
        QVERIFY(engine.webPages.value(1).isEmpty());
    }

    // Outro preset pôs no mesmo id o input de outro plugin: desativar não mexe nele.
    void deactivationLeavesAnotherPluginsInputAlone()
    {
        const auto host = context();
        QVERIFY(host->setInputWebPage(1, page(LocalPage)));
        inputs.setInputs({pluginInput(1, QStringLiteral("outro.plugin"))});
        engine.webPages.clear();
        host->clearRegistrations();
        QVERIFY(!engine.webPages.contains(1));
    }

    // O motor lembra quadro e página por input para refazer a cena; quando o mesmo id passa a
    // ser de outro plugin (outro preset), a lembrança não pode ir parar no input do outro.
    void rememberedOutputsFollowTheOwningPlugin()
    {
        BrowserSource remembered;
        remembered.url = LocalPage;
        PluginOutputs outputs;
        outputs.setFrame(4, PluginId, {QStringLiteral("/tmp/quadro.png"), {}});
        outputs.setPage(4, PluginId, remembered);

        outputs.adopt(pluginInput(4, PluginId)); // o mesmo plugin noutro preset: continua
        QVERIFY(outputs.hasPage(4));
        QCOMPARE(outputs.frame(4).file, QStringLiteral("/tmp/quadro.png"));

        outputs.adopt(pluginInput(4, QStringLiteral("outro.plugin")));
        QVERIFY(!outputs.hasPage(4));
        QVERIFY(!outputs.hasFrame(4));

        outputs.setPage(5, PluginId, remembered);
        Input camera;
        camera.id = 5;
        camera.kind = InputKind::Camera;
        outputs.adopt(camera);
        QVERIFY(!outputs.hasPage(5));
    }

    // Quadro que chega antes de o motor conhecer o input (dono vazio) fica para o dono que vier.
    void frameBeforeTheSceneIsKept()
    {
        PluginOutputs outputs;
        outputs.setFrame(6, {}, {QStringLiteral("/tmp/q.png"), {}});
        outputs.adopt(pluginInput(6, PluginId));
        QCOMPARE(outputs.frame(6).file, QStringLiteral("/tmp/q.png"));
        outputs.setPage(6, QStringLiteral("outro.plugin"), {});
        QVERIFY(!outputs.hasFrame(6));
    }

    // Quadro em memória (a libobs): só nos inputs do próprio plugin.
    void imageGoesOnlyToItsOwnInputs()
    {
        const auto host = context();
        QVERIFY(host->acceptsFrameImages());
        QImage frame(16, 9, QImage::Format_ARGB32_Premultiplied);
        frame.fill(Qt::green);
        host->setInputFrameImage(1, frame);
        host->setInputFrameImage(2, frame);
        host->setInputFrameImage(9, frame);
        QCOMPARE(engine.frameImages.keys(), QList<InputId>{1});
        QCOMPARE(engine.frameImages.value(1).pixelColor(0, 0), QColor(Qt::green));
    }

    // Motor sem quadros em memória (o simulado): o plugin fica sabendo e grava o PNG.
    void engineWithoutImagesAsksForThePng()
    {
        engine.frameImagesSupported = false;
        const auto host = context();
        QVERIFY(!host->acceptsFrameImages());
        host->setInputFrameImage(1, QImage(16, 9, QImage::Format_ARGB32_Premultiplied));
        QVERIFY(engine.frameImages.isEmpty());
    }

    // O último quadro lembrado é um só: imagem em memória ou arquivo, o mais novo.
    void rememberedFrameIsTheNewestOfImageOrFile()
    {
        PluginOutputs outputs;
        outputs.setFrame(7, PluginId, {QStringLiteral("/tmp/q.png"), {}});
        QImage image(16, 9, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::red);
        outputs.setFrame(7, PluginId, {{}, image});
        QVERIFY(outputs.frame(7).file.isEmpty());
        QCOMPARE(outputs.frame(7).image.pixelColor(0, 0), QColor(Qt::red));
        outputs.setFrame(7, PluginId, {QStringLiteral("/tmp/r.png"), {}});
        QVERIFY(outputs.frame(7).image.isNull());
        QCOMPARE(outputs.frame(7).file, QStringLiteral("/tmp/r.png"));
    }

    void oversizedPagesAreClamped()
    {
        const auto host = context();
        QVERIFY(host->setInputWebPage(1, {QUrl(LocalPage), QSize(20000, 4), true}));
        QCOMPARE(engine.webPages.value(1).size, QSize(BrowserSource::MaxSide, BrowserSource::MinSide));
    }
};

QTEST_MAIN(TestPluginWebPages)
#include "tst_pluginwebpages.moc"
