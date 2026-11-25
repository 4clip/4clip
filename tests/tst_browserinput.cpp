#include "ApiFunctions.h"
#include "ApiState.h"
#include "BrowserController.h"
#include "BrowserSource.h"
#include "BrowserUrl.h"
#include "DraftPreviewController.h"
#include "FakeEngine.h"
#include "InputCatalog.h"
#include "InputDraft.h"
#include "InputModel.h"
#include "InputsController.h"
#include "MediaController.h"
#include "MemorySecretStore.h"
#include "OutputController.h"
#include "OverlayController.h"
#include "ProjectSerializer.h"
#include "RecordingController.h"
#include "StreamingController.h"
#include "SwitcherController.h"
#include "TransitionsController.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

// Input Navegador: configuração no preset (BrowserSource), endereço (BrowserUrl), rascunho,
// adicionar e editar pelo InputsController, "Recarregar página" (BrowserController e prévia do
// "Adicionar input") e a API (BrowserReload, `url` no state), tudo com o FakeEngine.
class TestBrowserInput : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir dir;
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    TransitionsController *transitions = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    InputsController *library = nullptr;
    BrowserController *browser = nullptr;

    QString page(const QString &name) const
    {
        const QString path = dir.filePath(name);
        QFile file(path);
        if (file.open(QIODevice::WriteOnly))
            file.write("<html><body>placar</body></html>");
        return path;
    }

    QVariantMap draftFor(const QString &url, const QString &name = QStringLiteral("Placar")) const
    {
        QVariantMap draft = library->newDraft(InputKind::Browser);
        QVariantMap settings = draft.value(QStringLiteral("settings")).toMap();
        settings.insert(QStringLiteral("url"), url);
        draft.insert(QStringLiteral("settings"), settings);
        draft.insert(QStringLiteral("name"), name);
        return draft;
    }

    int addCamera()
    {
        return library->add({{QStringLiteral("kind"), int(InputKind::Camera)},
                             {QStringLiteral("name"), QStringLiteral("Câmera")},
                             {QStringLiteral("settings"), QVariantMap{{QStringLiteral("device"), QStringLiteral("cam-1")}}}});
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        transitions = new TransitionsController(this);
        switcher = new SwitcherController(engine, inputs, transitions, this);
        overlays = new OverlayController(engine, inputs, this);
        library = new InputsController(engine, inputs, switcher, overlays, this);
        browser = new BrowserController(engine, inputs, this);
    }

    void cleanup()
    {
        for (QObject *each : std::initializer_list<QObject *>{browser, library, overlays, switcher, transitions, inputs, engine})
            delete each;
    }

    void browserIsAvailableWithAudio()
    {
        QVERIFY(InputCatalog::isAvailable(InputKind::Browser));
        QVERIFY(InputKind::hasAudio(InputKind::Browser));
    }

    void defaultsFollowTheMockup()
    {
        const BrowserSource source = BrowserSource::fromSettings({});
        QCOMPARE(source.size, QSize(1920, 1080));
        QCOMPARE(source.fps, 30);
        QCOMPARE(source.zoomPercent, 100);
        QVERIFY(source.transparent);
        QVERIFY(!source.pageAudio);
        QVERIFY(!source.reloadOnAir);
        QVERIFY(!source.stopOffAir);
        const BrowserSource drafted =
            BrowserSource::fromSettings(library->newDraft(InputKind::Browser).value(QStringLiteral("settings")).toMap());
        QCOMPARE(drafted, BrowserSource());
    }

    void handEditedPresetValuesGoBackToLimits()
    {
        const BrowserSource source = BrowserSource::fromSettings({{QStringLiteral("width"), 99999},
                                                                  {QStringLiteral("height"), 2},
                                                                  {QStringLiteral("fps"), 7},
                                                                  {QStringLiteral("zoom"), 133}});
        QCOMPARE(source.size, QSize(BrowserSource::MaxSide, BrowserSource::MinSide));
        QCOMPARE(source.fps, BrowserSource::DefaultFps);
        QCOMPARE(source.zoomPercent, BrowserSource::DefaultZoomPercent);
    }

    void settingsRoundTrip()
    {
        BrowserSource source;
        source.url = QStringLiteral("http://localhost:3000/placar");
        source.size = QSize(1080, 1920);
        source.fps = 15;
        source.zoomPercent = 150;
        source.transparent = false;
        source.css = QStringLiteral("body { font-size: 40px; }");
        source.pageAudio = true;
        source.reloadOnAir = true;
        source.stopOffAir = true;
        QCOMPARE(BrowserSource::fromSettings(source.toSettings()), source);
    }

    void urlProblems_data()
    {
        QTest::addColumn<QString>("url");
        QTest::addColumn<QString>("mentions"); // vazio: sem problema
        QTest::newRow("vazio") << "" << "endereço";
        QTest::newRow("porta do atalho") << "http://localhost:[PORTA]/overlay" << "[PORTA]";
        QTest::newRow("id da live") << "https://www.youtube.com/live_chat?v=[ID-DA-LIVE]" << "[ID-DA-LIVE]";
        QTest::newRow("ftp") << "ftp://servidor/arquivo" << "http://";
        QTest::newRow("sem servidor") << "http://" << "servidor";
        QTest::newRow("arquivo que não existe") << "file:///nao/existe/placar.html" << "placar.html";
        QTest::newRow("https") << "https://igreja.example/telao" << "";
        QTest::newRow("sem esquema") << "localhost:3000/overlay" << "";
        QTest::newRow("ipv6") << "http://[::1]:8080/" << "";
        QTest::newRow("site do atalho") << "https://[SITE-DA-IGREJA]/telao" << "[SITE-DA-IGREJA]";
        // Colchetes na query (frameworks de overlay, APIs) não são o [PORTA] dos atalhos.
        QTest::newRow("colchetes na query") << "https://placar.example/overlay?campos[time]=casa" << "";
        QTest::newRow("colchetes em localhost") << "http://localhost:3000/?filter[name]=a" << "";
        // Esquemas que o CEF abriria e o 4clip não aceita.
        QTest::newRow("javascript") << "javascript:alert(1)" << "http://";
        QTest::newRow("data") << "data:text/html,<h1>oi</h1>" << "http://";
        QTest::newRow("about") << "about:blank" << "http://";
        QTest::newRow("chrome") << "chrome://gpu" << "http://";
        QTest::newRow("rota interna de arquivo") << "http://absolute/Users/x/placar.html" << "file://";
    }

    void urlProblems()
    {
        QFETCH(QString, url);
        QFETCH(QString, mentions);
        const QString problem = BrowserUrl::problem(url);
        if (mentions.isEmpty())
            QVERIFY2(problem.isEmpty(), qPrintable(problem));
        else
            QVERIFY2(problem.contains(mentions, Qt::CaseInsensitive), qPrintable(problem));
    }

    void localFilesOpenAsFileUrls()
    {
        const QString file = page(QStringLiteral("placar.html"));
        QVERIFY(BrowserUrl::problem(file).isEmpty());
        QVERIFY(BrowserUrl::problem(QUrl::fromLocalFile(file).toString()).isEmpty());
        QCOMPARE(BrowserUrl::localFile(file), file);
        QCOMPARE(BrowserUrl::label(file), QStringLiteral("placar.html"));
        QCOMPARE(BrowserUrl::resolved(QStringLiteral("localhost:3000")), QUrl(QStringLiteral("http://localhost:3000")));
        QCOMPARE(BrowserUrl::label(QStringLiteral("http://localhost:3000/x")), QStringLiteral("localhost:3000"));
        QVERIFY(BrowserUrl::localFile(QStringLiteral("https://igreja.example")).isEmpty());
    }

    void draftShowsTheHostAndRefusesPlaceholders()
    {
        const Input ready = InputDraft::toInput(draftFor(QStringLiteral("http://localhost:3000/placar")), 1);
        QCOMPARE(ready.detail, QStringLiteral("Navegador · localhost:3000"));
        QVERIFY(InputDraft::validate(ready).isEmpty());

        QCOMPARE(library->add(draftFor(QStringLiteral("http://localhost:[PORTA]/placar"))), NoInput);
        QVERIFY(library->lastError().contains(QStringLiteral("[PORTA]")));
        QVERIFY(engine->addedInputs.isEmpty());
    }

    void addAndEditReachTheEngine()
    {
        const int id = library->add(draftFor(QStringLiteral("http://localhost:3000/placar")));
        QVERIFY(id != NoInput);
        QCOMPARE(engine->addedInputs, QList<InputId>{id});

        QVariantMap draft = library->draftFor(id);
        QVariantMap settings = draft.value(QStringLiteral("settings")).toMap();
        settings.insert(QStringLiteral("css"), QStringLiteral("body { zoom: 2 }"));
        draft.insert(QStringLiteral("settings"), settings);
        QVERIFY(library->update(id, draft));
        QCOMPARE(engine->updatedInputs, QList<InputId>{id});
        QCOMPARE(BrowserSource::fromSettings(inputs->find(id)->settings).css, QStringLiteral("body { zoom: 2 }"));
    }

    void presetKeepsTheBrowserByName()
    {
        const int id = library->add(draftFor(QStringLiteral("https://igreja.example/telao")));
        Project project;
        project.name = QStringLiteral("Evento");
        project.inputs = inputs->inputs();
        const QByteArray json = ProjectSerializer::toJson(project);
        QVERIFY(json.contains("\"Browser\""));
        Project loaded;
        QString error;
        QVERIFY2(ProjectSerializer::fromJson(json, &loaded, &error), qPrintable(error));
        QCOMPARE(loaded.inputs.size(), 1);
        QCOMPARE(loaded.inputs.first().kind, InputKind::Browser);
        QCOMPARE(BrowserSource::fromSettings(loaded.inputs.first().settings),
                 BrowserSource::fromSettings(inputs->find(id)->settings));
    }

    void reloadOnlyForBrowserInputs()
    {
        const int page = library->add(draftFor(QStringLiteral("https://igreja.example/telao")));
        const int camera = addCamera();
        QVERIFY(browser->reload(page));
        QVERIFY(!browser->reload(camera));
        QVERIFY(!browser->reload(999));
        QCOMPARE(engine->browserReloads, QList<InputId>{page});
    }

    void draftPreviewReloadRebuildsTheShownSource()
    {
        engine->draftPreview = true;
        DraftPreviewController preview(engine, inputs);
        preview.reload(); // nada na tela: nada a refazer
        QCOMPARE(engine->draftClears, 0);
        preview.show(draftFor(QStringLiteral("https://igreja.example/telao")));
        QTRY_COMPARE(engine->draftPreviews.size(), 1);
        preview.reload();
        QCOMPARE(engine->draftClears, 1);
        QCOMPARE(engine->draftPreviews.size(), 2);
        QCOMPARE(engine->draftPreviews.last().kind, InputKind::Browser);
    }

    void apiReloadsAndShowsTheUrl()
    {
        const int page = library->add(draftFor(QStringLiteral("https://igreja.example/telao"), QStringLiteral("Telão")));
        addCamera();
        MemorySecretStore store;
        StreamingController streaming(&store, keepChosenMix);
        RecordingController recording([] { return QStringLiteral("Evento"); }, {}, keepChosenMix);
        OutputController output(engine, &streaming, &recording);
        MediaController media(engine, inputs);
        ApiTargets targets{inputs, switcher, overlays, &output, &media};
        targets.browser = browser;
        ApiFunctions functions(targets);

        const ApiResult ok = functions.execute(QStringLiteral("BrowserReload"), {{QStringLiteral("input"), QStringLiteral("Telão")}},
                                               allApiPermissions());
        QVERIFY2(ok.ok, qPrintable(ok.error));
        QCOMPARE(engine->browserReloads, QList<InputId>{page});
        QVERIFY(!functions.execute(QStringLiteral("BrowserReload"), {}, allApiPermissions()).ok);
        const ApiResult camera = functions.execute(QStringLiteral("BrowserReload"), {{QStringLiteral("input"), QStringLiteral("2")}},
                                                   allApiPermissions());
        QVERIFY(!camera.ok);
        QVERIFY(camera.error.contains(QStringLiteral("Navegador")));
        QVERIFY(functions.execute(QStringLiteral("BrowserReload"), {{QStringLiteral("input"), QStringLiteral("1")}},
                                  ApiPermissions(ApiPermission::Read)).isForbidden());

        ApiState state(targets);
        const QJsonObject json = state.state().value(QStringLiteral("inputs")).toArray().first().toObject();
        QCOMPARE(json.value(QStringLiteral("kind")).toString(), QStringLiteral("browser"));
        QCOMPARE(json.value(QStringLiteral("url")).toString(), QStringLiteral("https://igreja.example/telao"));
        QVERIFY(!state.state().value(QStringLiteral("inputs")).toArray().last().toObject().contains(QStringLiteral("url")));
    }
};

QTEST_MAIN(TestBrowserInput)
#include "tst_browserinput.moc"
