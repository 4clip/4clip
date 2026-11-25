#include "ApiState.h"
#include "DemoProject.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "MediaController.h"
#include "MemorySecretStore.h"
#include "OutputController.h"
#include "OverlayController.h"
#include "PerformanceStats.h"
#include "PresetsController.h"
#include "RecordingController.h"
#include "StreamingController.h"
#include "SwitcherController.h"
#include "WebhookEventSource.h"

#include <QJsonArray>
#include <QSettings>
#include <QTemporaryDir>
#include <QTemporaryFile>
#include <QTest>

#include <memory>

using namespace fourclip;
using fourclip::test::FakeEngine;

// Eventos de webhook a partir das mudanças reais do switcher, das saídas, dos presets e do
// desempenho (FakeEngine). Projeto de demonstração: program = 1, preview = 4, overlay 2 = 9.
class TestWebhookEvents : public QObject
{
    Q_OBJECT

private:
    struct Event
    {
        QString name;
        QJsonObject data;
    };

    QTemporaryDir dir;
    std::unique_ptr<QSettings> settings;
    FakeEngine *engine = nullptr;
    bool benchmarking = false; // teste de desempenho rodando
    InputModel *inputs = nullptr;
    TransitionsController *transitions = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    MemorySecretStore secrets;
    StreamingController *streaming = nullptr;
    RecordingController *recording = nullptr;
    OutputController *output = nullptr;
    MediaController *media = nullptr;
    PerformanceStats *stats = nullptr;
    PresetsController *presets = nullptr;
    ApiState *state = nullptr;
    WebhookEventSource *source = nullptr;
    QDateTime clock {QDate(2026, 11, 15), QTime(10, 0)};
    Project current;
    QList<Event> events;

    QStringList names() const
    {
        QStringList list;
        for (const Event &event : events)
            list.append(event.name);
        return list;
    }

    Event last(const QString &name) const
    {
        for (qsizetype i = events.size() - 1; i >= 0; --i) {
            if (events.at(i).name == name)
                return events.at(i);
        }
        return {};
    }

    void createPresets()
    {
        PresetsController::Hooks hooks {[this] { return current; },
            [this](const Project &project) {
                source->beginProjectChange();
                current = project;
                inputs->setInputs(project.inputs);
                switcher->reset(project.program, project.preview);
                source->endProjectChange();
            },
            [this](const QString &name, const QString &) { current.name = name; },
            {}};
        presets = new PresetsController(PresetHistory(settings.get()), hooks, this);
    }

    void createSource()
    {
        WebhookEventSource::Parts parts;
        parts.state = state;
        parts.inputs = inputs;
        parts.switcher = switcher;
        parts.output = {engine, output, streaming, nullptr, [this] { return clock; }};
        parts.system = {engine, presets, stats, inputs, [this] { return current.name; }, QStringLiteral("1.4.2"),
            [this] { return benchmarking; }};
        source = new WebhookEventSource(std::move(parts), this);
        connect(source, &WebhookEventSource::occurred, this,
            [this](const QString &name, const QJsonObject &data) { events.append({name, data}); });
    }

private slots:
    void init()
    {
        settings = std::make_unique<QSettings>(dir.filePath(QStringLiteral("settings.ini")), QSettings::IniFormat);
        current = makeDemoProject();
        current.name = QStringLiteral("Evento de domingo");
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        inputs->setInputs(current.inputs);
        transitions = new TransitionsController(this);
        switcher = new SwitcherController(engine, inputs, transitions, this);
        switcher->reset(current.program, current.preview);
        overlays = new OverlayController(engine, inputs, this);
        overlays->reset(current.overlays);
        streaming = new StreamingController(&secrets, keepChosenMix, this);
        recording = new RecordingController([] { return QStringLiteral("Evento"); }, {}, keepChosenMix, this);
        recording->update({{QStringLiteral("folder"), dir.path()}});
        output = new OutputController(engine, streaming, recording, this);
        media = new MediaController(engine, inputs, this);
        stats = new PerformanceStats(engine, this);
        state = new ApiState({inputs, switcher, overlays, output, media}, this);
        createPresets();
        createSource();
        events.clear();
    }

    void cleanup()
    {
        delete source;
        delete presets;
        delete state;
        delete stats;
        delete media;
        delete output;
        delete recording;
        delete streaming;
        delete overlays;
        delete switcher;
        delete inputs;
        delete engine;
        settings.reset();
    }

    void cutEmitsProgramAndPreview()
    {
        switcher->cut();
        QCOMPARE(names(), (QStringList {QStringLiteral("input.program"), QStringLiteral("input.preview")}));
        const QJsonObject program = last(QStringLiteral("input.program")).data;
        QCOMPARE(program.value(QStringLiteral("input")).toObject().value(QStringLiteral("name")).toString(),
            QStringLiteral("Boas-vindas"));
        QCOMPARE(program.value(QStringLiteral("input")).toObject().value(QStringLiteral("type")).toString(),
            QStringLiteral("title"));
        QCOMPARE(program.value(QStringLiteral("input")).toObject().value(QStringLiteral("number")).toInt(), 4);
        QCOMPARE(program.value(QStringLiteral("previous")).toObject().value(QStringLiteral("id")).toInt(), 1);
        QCOMPARE(program.value(QStringLiteral("transition")).toString(), QStringLiteral("cut"));
        QCOMPARE(program.value(QStringLiteral("duration_ms")).toInt(), 0);
    }

    void fadeSaysWhichTransitionAndHowLong()
    {
        switcher->runTransition(QStringLiteral("Fade"));
        engine->finish();
        const QJsonObject program = last(QStringLiteral("input.program")).data;
        QCOMPARE(program.value(QStringLiteral("transition")).toString(), QStringLiteral("fade"));
        QCOMPARE(program.value(QStringLiteral("duration_ms")).toInt(), 500);
        // cutDirect depois de um Fade: a transição do evento é a do corte, não a anterior.
        switcher->cutDirect(9);
        QCOMPARE(last(QStringLiteral("input.program")).data.value(QStringLiteral("transition")).toString(),
            QStringLiteral("cut"));
    }

    void numberedButtonsKeepTheKindAndSendTheName()
    {
        transitions->setButton(0, TransitionSpec::of(TransitionKind::Stinger, 900)); // vira "Stinger 1"
        QTemporaryFile video; // um Stinger sem vídeo iria ao ar (e ao evento) como Fade
        QVERIFY(video.open());
        transitions->setStingerVideo(3, video.fileName());
        switcher->runTransition(QStringLiteral("Stinger 2"));
        engine->finish();
        const QJsonObject program = last(QStringLiteral("input.program")).data;
        QCOMPARE(program.value(QStringLiteral("transition")).toString(), QStringLiteral("stinger"));
        QCOMPARE(program.value(QStringLiteral("transition_name")).toString(), QStringLiteral("Stinger 2"));
        QCOMPARE(program.value(QStringLiteral("duration_ms")).toInt(), 1200);
        switcher->cut();
        QCOMPARE(last(QStringLiteral("input.program")).data.value(QStringLiteral("transition_name")).toString(),
            QStringLiteral("Cut"));
    }

    // O evento diz o que foi ao ar: Stinger sem vídeo roda como Fade.
    void stingerWithoutVideoIsSentAsFade()
    {
        switcher->runTransition(QStringLiteral("Stinger"));
        engine->finish();
        const QJsonObject program = last(QStringLiteral("input.program")).data;
        QCOMPARE(program.value(QStringLiteral("transition")).toString(), QStringLiteral("fade"));
        QCOMPARE(program.value(QStringLiteral("transition_name")).toString(), QStringLiteral("Stinger"));
    }

    void renamingTheProgramInputIsNotAnEvent()
    {
        Input pulpit = *inputs->find(1);
        pulpit.name = QStringLiteral("Câmera Púlpito 2");
        QVERIFY(inputs->replace(pulpit));
        QVERIFY(events.isEmpty());
    }

    void overlaysOnAndOff()
    {
        overlays->toggle(0, 5);
        overlays->clear(1);
        QCOMPARE(names(), (QStringList {QStringLiteral("overlay.on"), QStringLiteral("overlay.off")}));
        QCOMPARE(events.at(0).data.value(QStringLiteral("overlay")).toInt(), 1);
        QCOMPARE(events.at(0).data.value(QStringLiteral("input")).toObject().value(QStringLiteral("id")).toInt(), 5);
        QCOMPARE(events.at(1).data.value(QStringLiteral("overlay")).toInt(), 2);
        QCOMPARE(events.at(1).data.value(QStringLiteral("input")).toObject().value(QStringLiteral("id")).toInt(), 9);
    }

    void inputsAddedAndRemoved()
    {
        Input extra;
        extra.id = inputs->nextId();
        extra.name = QStringLiteral("Vídeo dos avisos");
        extra.kind = InputKind::Video;
        inputs->append(extra);
        QCOMPARE(names(), QStringList {QStringLiteral("input.added")});
        QCOMPARE(last(QStringLiteral("input.added"))
                     .data.value(QStringLiteral("input"))
                     .toObject()
                     .value(QStringLiteral("type"))
                     .toString(),
            QStringLiteral("video"));
        events.clear();
        inputs->remove(7);
        QVERIFY(names().contains(QStringLiteral("input.removed")));
        const QJsonObject removed
            = last(QStringLiteral("input.removed")).data.value(QStringLiteral("input")).toObject();
        QCOMPARE(removed.value(QStringLiteral("name")).toString(), QStringLiteral("Avisos da semana"));
        QCOMPARE(removed.value(QStringLiteral("number")).toInt(), 7);
    }

    void openingAPresetIsOnlyPresetLoaded()
    {
        const QString path = dir.filePath(QStringLiteral("evento.4clip"));
        Project other = current;
        other.program = 2;
        other.inputs.removeLast();
        current = other;
        QVERIFY(presets->saveAs(path, QStringLiteral("Evento de domingo"), {}));
        QCOMPARE(names(), QStringList {QStringLiteral("preset.saved")});
        QCOMPARE(events.first().data.value(QStringLiteral("autosave")).toBool(), false);
        events.clear();
        QVERIFY(presets->openPreset(path));
        QCOMPARE(names(), QStringList {QStringLiteral("preset.loaded")});
        QCOMPARE(events.first().data.value(QStringLiteral("inputs")).toInt(), int(other.inputs.size()));
        QCOMPARE(events.first().data.value(QStringLiteral("path")).toString(), path);
        // Depois de aberto, o switcher volta a gerar eventos normalmente.
        switcher->cut();
        QVERIFY(names().contains(QStringLiteral("input.program")));
    }

    void streamStartedCarriesThePublicAddress()
    {
        const QString first = streaming->addDestination(QStringLiteral("custom"));
        streaming->updateDestination(first, {{QStringLiteral("server"), QStringLiteral("rtmp://igreja.org/live")}});
        streaming->setKey(first, QStringLiteral("chave"));
        const QString second = streaming->addDestination(QStringLiteral("youtube"));
        streaming->setKey(second, QStringLiteral("chave"));
        const QString watchUrl = QStringLiteral("https://www.youtube.com/watch?v=VIDEO_ID");
        streaming->updateDestination(second, {{QStringLiteral("watchUrl"), watchUrl}});
        output->toggleStreaming();
        // O primeiro destino ligado que informa endereço, não o primeiro da lista.
        QCOMPARE(last(QStringLiteral("stream.started")).data.value(QStringLiteral("watch_url")).toString(), watchUrl);
    }

    void streamStartedWithoutPublicAddressSendsNull()
    {
        const QString id = streaming->addDestination(QStringLiteral("youtube"));
        streaming->setKey(id, QStringLiteral("chave"));
        // Um endereço que não é http/https é recusado e não vai para o webhook.
        streaming->updateDestination(id, {{QStringLiteral("watchUrl"), QStringLiteral("javascript:alert(1)")}});
        const QString off = streaming->addDestination(QStringLiteral("facebook"));
        streaming->updateDestination(off, {{QStringLiteral("watchUrl"), QStringLiteral("https://facebook.com/igreja/live")},
                                              {QStringLiteral("enabled"), false}});
        output->toggleStreaming();
        const QJsonObject data = last(QStringLiteral("stream.started")).data;
        QVERIFY(data.contains(QStringLiteral("watch_url")));
        QVERIFY(data.value(QStringLiteral("watch_url")).isNull());
    }

    void streamingStartsReconnectsAndStops()
    {
        const QString id = streaming->addDestination(QStringLiteral("youtube"));
        streaming->setKey(id, QStringLiteral("chave"));
        output->toggleStreaming();
        QCOMPARE(names(), QStringList {QStringLiteral("stream.started")});
        QCOMPARE(events.first().data.value(QStringLiteral("destinations")).toArray(),
            QJsonArray {QStringLiteral("YouTube")});
        OutputStats sample;
        sample.stalledTargets = 1;
        emit engine->outputStatsUpdated(sample); // começo: ainda não enviou nada
        QCOMPARE(names().size(), 1);
        sample = {};
        sample.streamKbps = 6000;
        emit engine->outputStatsUpdated(sample);
        sample.streamKbps = 0;
        sample.stalledTargets = 1;
        emit engine->outputStatsUpdated(sample);
        emit engine->outputStatsUpdated(sample); // a mesma queda: um aviso só
        QCOMPARE(names().count(QStringLiteral("stream.reconnecting")), 1);
        QCOMPARE(last(QStringLiteral("stream.reconnecting")).data.value(QStringLiteral("attempt")).toInt(), 1);
        clock = clock.addSecs(90);
        output->toggleStreaming();
        QCOMPARE(names().last(), QStringLiteral("stream.stopped"));
        QCOMPARE(last(QStringLiteral("stream.stopped")).data.value(QStringLiteral("duration_s")).toInt(), 90);
    }

    void recordingStartsAndStopsWithTheFile()
    {
        output->toggleRecording();
        QCOMPARE(names(), QStringList {QStringLiteral("recording.started")});
        const QString file = last(QStringLiteral("recording.started")).data.value(QStringLiteral("file")).toString();
        QVERIFY(file.startsWith(dir.path()));
        clock = clock.addSecs(60);
        output->toggleRecording();
        QCOMPARE(last(QStringLiteral("recording.stopped")).data.value(QStringLiteral("file")).toString(), file);
        QCOMPARE(last(QStringLiteral("recording.stopped")).data.value(QStringLiteral("duration_s")).toInt(), 60);
    }

    void performanceWarningOncePerProblem()
    {
        for (int i = 0; i < 10; ++i)
            emit engine->statsUpdated(30.0, 12.0, 96.0, 40.0);
        QCOMPARE(names(), QStringList {QStringLiteral("performance.warning")});
        QCOMPARE(events.first().data.value(QStringLiteral("cpu_percent")).toDouble(), 96.0);
        QCOMPARE(events.first().data.value(QStringLiteral("gpu_percent")).toDouble(), 40.0);
    }

    // O teste de desempenho carrega o computador de propósito: nem a CPU alta nem os quadros
    // atrasados dele viram aviso, nem logo depois que ele acaba.
    void performanceTestDoesNotWarn()
    {
        benchmarking = true;
        OutputStats lagging;
        for (int i = 0; i < 10; ++i) {
            lagging.laggedFrames += 4;
            emit engine->outputStatsUpdated(lagging);
            emit engine->statsUpdated(30.0, 12.0, 96.0, 40.0);
        }
        benchmarking = false;
        for (int i = 0; i < 3; ++i)
            emit engine->statsUpdated(30.0, 12.0, 20.0, 10.0);
        QVERIFY(names().isEmpty());
    }

    // O motor libobs manda -1 quando não mede a GPU.
    void unknownGpuIsNull()
    {
        for (int i = 0; i < 10; ++i)
            emit engine->statsUpdated(30.0, 12.0, 96.0, -1.0);
        QCOMPARE(names(), QStringList {QStringLiteral("performance.warning")});
        QVERIFY(events.first().data.value(QStringLiteral("gpu_percent")).isNull());
    }

    void appStartedHasVersion()
    {
        source->announceStartup();
        QCOMPARE(names(), QStringList {QStringLiteral("app.started")});
        QCOMPARE(events.first().data.value(QStringLiteral("version")).toString(), QStringLiteral("1.4.2"));
    }
};

QTEST_MAIN(TestWebhookEvents)
#include "tst_webhookevents.moc"
