#include "DemoProject.h"
#include "MissingMedia.h"
#include "ProjectSerializer.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>

using namespace fourclip;

// Arquivo .4clip: ida e volta sem perder nada, versões, tipos desconhecidos e mídias faltando.
class TestProjectSerializer : public QObject
{
    Q_OBJECT

private:
    static QJsonObject withItemOverlays(QJsonObject rundown, const QJsonArray &overlays)
    {
        QJsonArray items = rundown.value(QStringLiteral("items")).toArray();
        QJsonObject first = items.at(0).toObject();
        first.insert(QStringLiteral("overlays"), overlays);
        items.replace(0, first);
        rundown.insert(QStringLiteral("items"), items);
        return rundown;
    }

    // Um gatilho no canal 4 (índice 3, que não existe mais) e outro no último canal de hoje.
    static QJsonArray withFirstInputTriggers(QJsonArray inputs, InputId input)
    {
        const auto overlayIn = [input](int channel) {
            return QJsonObject{{QStringLiteral("when"), QStringLiteral("onAir")},
                               {QStringLiteral("action"), QStringLiteral("overlayIn")},
                               {QStringLiteral("channel"), channel},
                               {QStringLiteral("input"), input}};
        };
        QJsonObject first = inputs.at(0).toObject();
        first.insert(QStringLiteral("triggers"), QJsonArray{overlayIn(LegacyOverlayChannelCount - 1),
                                                            overlayIn(OverlayChannelCount - 1)});
        inputs.replace(0, first);
        return inputs;
    }

    static QJsonObject overlayShortcut(int number)
    {
        return {{QStringLiteral("id"), QStringLiteral("overlay-%1").arg(number)},
                {QStringLiteral("keys"), QStringLiteral("Meta+%1").arg(number)},
                {QStringLiteral("action"), QStringLiteral("overlayToggle")},
                {QStringLiteral("number"), number}};
    }

    static Project richProject()
    {
        Project project = makeDemoProject();
        project.description = QStringLiteral("Domingo de manhã");
        Input &camera = project.inputs[0];
        camera.image.contrast = 1.3;
        camera.image.chroma.enabled = true;
        camera.image.luma = {true, 25, 10};
        camera.placement = {0.5, 0.2, -0.1, 10.0, {1, 2, 3, 4}};
        camera.audio = {3.0, 80, true, true};
        camera.minimized = true;
        camera.layers = {{9, {}}};
        camera.triggers = {{Trigger::When::OnAir, Trigger::Action::OverlayIn, 1, 9, {}, {}}};
        camera.settings.insert(QStringLiteral("items"),
                               QVariantList{QVariantMap{{QStringLiteral("file"), QStringLiteral("/a.png")},
                                                        {QStringLiteral("seconds"), 8}}});
        return project;
    }

    // Transmissão, atalho do preset e multiview diferentes do padrão (as partes opcionais).
    static Project projectWithParts()
    {
        Project project = makeDemoProject();
        StreamDestination destination;
        destination.id = QStringLiteral("destino-1");
        destination.service = StreamDestination::Service::Custom;
        destination.server = QStringLiteral("rtmp://igreja.org/live");
        destination.quality = StreamDestination::Quality::Medium;
        destination.encoder = StreamDestination::Encoder::Software;
        destination.audioKbps = 128;
        project.streaming.destinations = {destination};
        project.streaming.reconnect = false;
        project.streaming.recordWithStream = true;

        Shortcut shortcut;
        shortcut.id = QStringLiteral("atalho-1");
        shortcut.keys = QStringLiteral("Ctrl+1");
        shortcut.action = Shortcut::Action::PreviewInput;
        shortcut.input = project.inputs.first().id;
        shortcut.presetScoped = true;
        project.shortcuts = {shortcut};

        project.outputs.multiview.layout = MultiviewSettings::Layout::Grid2x2;
        project.outputs.multiview.clock = false;
        project.outputs.outputs[1].active = true;
        return project;
    }

    static QJsonObject rootOf(const Project &project)
    {
        return QJsonDocument::fromJson(ProjectSerializer::toJson(project)).object();
    }

private slots:
    void roundTripKeepsEverything()
    {
        const Project original = richProject();
        Project back;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(ProjectSerializer::toJson(original), &back, &error));

        QCOMPARE(back.name, original.name);
        QCOMPARE(back.description, original.description);
        QCOMPARE(back.format.label(), original.format.label());
        QCOMPARE(back.groups.size(), original.groups.size());
        QCOMPARE(back.groups.first().color, original.groups.first().color);
        QCOMPARE(back.audioChannels.size(), original.audioChannels.size());
        QCOMPARE(back.audioChannels.first().master, true);
        QCOMPARE(back.program, original.program);
        QCOMPARE(back.preview, original.preview);
        QCOMPARE(back.overlays, original.overlays);
        QCOMPARE(back.inputs.size(), original.inputs.size());
        for (qsizetype i = 0; i < original.inputs.size(); ++i) {
            const Input &a = original.inputs.at(i);
            const Input &b = back.inputs.at(i);
            QCOMPARE(b.id, a.id);
            QCOMPARE(b.name, a.name);
            QCOMPARE(b.kind, a.kind);
            QCOMPARE(b.detail, a.detail);
            QCOMPARE(b.slide, a.slide);
            QCOMPARE(b.groups, a.groups);
            QCOMPARE(b.muted, a.muted);
            QCOMPARE(b.minimized, a.minimized);
            QCOMPARE(b.image, a.image);
            QCOMPARE(b.placement, a.placement);
            QCOMPARE(b.audio, a.audio);
            QCOMPARE(b.layers, a.layers);
            QCOMPARE(b.triggers, a.triggers);
        }
        QCOMPARE(back.inputs.first().settings.value(QStringLiteral("items")).toList().size(), 1);
    }

    // Nada no caminho do preset filtra as chaves novas da câmera.
    void frameFitAndResolutionSurviveRoundTrip()
    {
        Project original = makeDemoProject();
        original.inputs[0].settings.insert(QStringLiteral("frameFit"), QStringLiteral("fill"));
        original.inputs[0].settings.insert(QStringLiteral("resolution"), QStringLiteral("1280x720"));
        Project back;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(ProjectSerializer::toJson(original), &back, &error));
        QCOMPARE(back.inputs.first().settings.value(QStringLiteral("frameFit")).toString(), QStringLiteral("fill"));
        QCOMPARE(back.inputs.first().settings.value(QStringLiteral("resolution")).toString(), QStringLiteral("1280x720"));
    }

    // O modelo do título vai pelo nome; o Pregador do projeto de exemplo é lower third.
    void slideLayoutIsWrittenByName()
    {
        const QJsonArray inputs = rootOf(makeDemoProject()).value(QStringLiteral("inputs")).toArray();
        const auto layoutOf = [&inputs](int index) {
            return inputs.at(index).toObject().value(QStringLiteral("slide")).toObject().value(QStringLiteral("layout"));
        };
        QCOMPARE(layoutOf(3).toString(), QStringLiteral("fullScreen")); // Boas-vindas
        QCOMPARE(layoutOf(4).toString(), QStringLiteral("lowerThird")); // Pregador
    }

    // Presets de antes do campo: tela cheia, menos os títulos que os modelos criavam como lower
    // third (detalhe "Título · lower third", em português ou inglês). Plugins nunca viram lower third.
    void presetWithoutLayoutGuessesFromDetail()
    {
        const QByteArray json = R"({"4clip": 1, "name": "X", "inputs": [
            {"id": 1, "name": "Boas-vindas", "kind": "Title", "detail": "Título · abertura",
             "slide": {"title": "A", "body": "B"}},
            {"id": 2, "name": "Pregador", "kind": "Title", "detail": "Título · lower third",
             "slide": {"title": "A", "body": "B"}},
            {"id": 3, "name": "Speaker", "kind": "Title", "detail": "Title · Lower Third", "slide": {}},
            {"id": 4, "name": "Câmera", "kind": "Camera", "detail": "Câmera · lower third"},
            {"id": 5, "name": "Escolhido", "kind": "Title", "detail": "Título · lower third",
             "slide": {"title": "A", "layout": "fullScreen"}}]})";
        Project project;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(json, &project, &error));
        QCOMPARE(project.inputs.size(), 5);
        QCOMPARE(project.inputs.at(0).slide.layout, SlideLayout::FullScreen);
        QCOMPARE(project.inputs.at(1).slide.layout, SlideLayout::LowerThird);
        QCOMPARE(project.inputs.at(2).slide.layout, SlideLayout::LowerThird);
        QCOMPARE(project.inputs.at(3).slide.layout, SlideLayout::FullScreen);
        QCOMPARE(project.inputs.at(4).slide.layout, SlideLayout::FullScreen); // o campo vence o detalhe
    }

    void kindIsWrittenByName()
    {
        const QJsonObject root = QJsonDocument::fromJson(ProjectSerializer::toJson(makeDemoProject())).object();
        QCOMPARE(root.value(QStringLiteral("4clip")).toInt(), ProjectSerializer::CurrentVersion);
        const QJsonObject first = root.value(QStringLiteral("inputs")).toArray().first().toObject();
        QCOMPARE(first.value(QStringLiteral("kind")).toString(), QStringLiteral("Camera"));
    }

    void unknownKindIsSkippedWithWarning()
    {
        const QByteArray json = R"({"4clip": 1, "name": "X", "inputs": [
            {"id": 1, "name": "Hino", "kind": "PluginHymn"},
            {"id": 2, "name": "Câmera", "kind": "Camera"}]})";
        Project project;
        QString error;
        QStringList warnings;
        QVERIFY(ProjectSerializer::fromJson(json, &project, &error, &warnings));
        QCOMPARE(project.inputs.size(), 1);
        QCOMPARE(project.inputs.first().id, 2);
        QCOMPARE(warnings.size(), 1);
        QVERIFY(warnings.first().contains(QStringLiteral("Hino")));
    }

    void newerVersionIsRefused()
    {
        Project project;
        QString error;
        QVERIFY(!ProjectSerializer::fromJson(R"({"4clip": 99})", &project, &error));
        QVERIFY(!error.isEmpty());
    }

    void notAPresetIsRefused()
    {
        Project project;
        QString error;
        QVERIFY(!ProjectSerializer::fromJson("isto não é json", &project, &error));
        QVERIFY(!ProjectSerializer::fromJson(R"({"name": "sem versão"})", &project, &error));
    }

    void missingFieldsGetDefaults()
    {
        Project project;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(R"({"4clip": 1})", &project, &error));
        QCOMPARE(project.format.label(), VideoFormat().label());
        QCOMPARE(project.program, NoInput);
        QCOMPARE(project.overlays[0], NoInput);
    }

    void missingMediaListsFilesThatDoNotExist()
    {
        QTemporaryDir dir;
        const QString present = dir.filePath(QStringLiteral("logo.png"));
        QFile file(present);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.close();

        Project project;
        Input image;
        image.id = 1;
        image.name = QStringLiteral("Logo");
        image.settings = {{QStringLiteral("file"), present}};
        Input list;
        list.id = 2;
        list.name = QStringLiteral("Avisos");
        list.settings = {{QStringLiteral("items"),
                          QVariantList{QVariantMap{{QStringLiteral("file"), present}},
                                       QVariantMap{{QStringLiteral("file"), dir.filePath(QStringLiteral("x.mp4"))}}}}};
        project.inputs = {image, list};

        const QList<MissingFile> missing = MissingMedia::find(project);
        QCOMPARE(missing.size(), 1);
        QCOMPARE(missing.first().input, 2);
        QVERIFY(missing.first().file.endsWith(QStringLiteral("x.mp4")));
    }

    // --- Processamento de vídeo (Configurações › Vídeo e saída) ---

    void videoProcessingRoundTrip()
    {
        Project original = makeDemoProject();
        original.processing.scaleQuality = VideoProcessing::ScaleQuality::Lanczos;
        original.processing.hardwareDecoding = false;
        Project back;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(ProjectSerializer::toJson(original), &back, &error));
        QCOMPARE(back.processing, original.processing);
        const QJsonObject json = QJsonDocument::fromJson(ProjectSerializer::toJson(original))
                                     .object()
                                     .value(QStringLiteral("videoProcessing"))
                                     .toObject();
        QCOMPARE(json.value(QStringLiteral("scaleQuality")).toString(), QStringLiteral("lanczos"));
    }

    // Preset salvo antes do processamento existir: bicúbico e decodificação por hardware.
    void presetWithoutVideoProcessingUsesDefaults()
    {
        QJsonObject root = QJsonDocument::fromJson(ProjectSerializer::toJson(makeDemoProject())).object();
        root.remove(QStringLiteral("videoProcessing"));
        Project back;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(QJsonDocument(root).toJson(), &back, &error));
        QCOMPARE(back.processing, VideoProcessing{});
    }

    void invalidVideoProcessingFallsBackToDefaults()
    {
        QJsonObject root = QJsonDocument::fromJson(ProjectSerializer::toJson(makeDemoProject())).object();
        root.insert(QStringLiteral("videoProcessing"),
                    QJsonObject{{QStringLiteral("scaleQuality"), QStringLiteral("super")},
                                {QStringLiteral("hardwareDecoding"), QStringLiteral("false")}});
        Project back;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(QJsonDocument(root).toJson(), &back, &error));
        QCOMPARE(back.processing.scaleQuality, VideoProcessing::ScaleQuality::Bicubic);
        QVERIFY(back.processing.hardwareDecoding);

        root.insert(QStringLiteral("videoProcessing"), 42); // nem objeto é
        QVERIFY(ProjectSerializer::fromJson(QJsonDocument(root).toJson(), &back, &error));
        QCOMPARE(back.processing, VideoProcessing{});
    }
    void optionalPartsRoundTrip()
    {
        const Project original = projectWithParts();
        Project back;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(ProjectSerializer::toJson(original), &back, &error));

        QCOMPARE(back.parts, PresetParts{});
        QVERIFY(back.streaming == original.streaming);
        QVERIFY(back.shortcuts == original.shortcuts);
        QCOMPARE(back.outputs.multiview.layout, MultiviewSettings::Layout::Grid2x2);
        QCOMPARE(back.outputs.multiview.clock, false);
        QCOMPARE(back.outputs.outputs[1].active, true);
    }

    void partsListIsWritten()
    {
        Project project = projectWithParts();
        project.parts.shortcuts = false;
        const QJsonObject root = rootOf(project);
        // Campo a mais, não versão nova: um 4clip anterior abre o arquivo (e ignora "parts").
        QCOMPARE(root.value(QStringLiteral("4clip")).toInt(), 1);
        QCOMPARE(root.value(QStringLiteral("parts")).toVariant().toStringList(),
                 QStringList({QStringLiteral("streaming"), QStringLiteral("outputs")}));
    }

    void excludedPartsAreNotWrittenAndOpenWithDefaults()
    {
        Project original = projectWithParts();
        original.parts = PresetParts::fromNames({});
        const QJsonObject root = rootOf(original);
        QVERIFY(!root.contains(QStringLiteral("streaming")));
        QVERIFY(!root.contains(QStringLiteral("shortcuts")));
        QVERIFY(!root.contains(QStringLiteral("outputs")));
        QVERIFY(root.value(QStringLiteral("parts")).toArray().isEmpty());

        Project back;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(ProjectSerializer::toJson(original), &back, &error));
        QCOMPARE(back.parts, original.parts);
        QVERIFY(back.streaming == StreamSettings{});
        QVERIFY(back.shortcuts.isEmpty());
        QVERIFY(back.outputs == OutputSettings{});
        QCOMPARE(back.inputs.size(), original.inputs.size()); // o resto continua inteiro
    }

    void excludedPartIgnoresAKeyEditedByHand()
    {
        const QByteArray json = R"({"4clip": 1, "parts": ["shortcuts"],
            "streaming": {"destinations": [{"id": "d", "service": "facebook"}]}})";
        Project project;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(json, &project, &error));
        QVERIFY(!project.parts.streaming);
        QVERIFY(project.parts.shortcuts);
        QVERIFY(project.streaming.destinations.isEmpty());
    }

    // Preset sem "parts" (gravado antes dele): transmissão, atalhos e saídas abrem como sempre abriram.
    void versionOnePresetKeepsEveryPart()
    {
        // "\/" em vez de "/": o moc lê "//" dentro de string crua de várias linhas como comentário
        // e deixa de achar a classe (vtable ausente no link).
        const QByteArray json = R"({"4clip": 1, "name": "Antigo",
            "streaming": {"destinations": [{"id": "d1", "service": "custom", "server": "rtmp:\/\/igreja.org\/live",
                                            "quality": "economy"}], "reconnect": false},
            "shortcuts": [{"id": "a1", "keys": "Ctrl+2", "action": "cut"}],
            "outputs": {"multiview": {"layout": "2x2", "clock": false}}})";
        Project project;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(json, &project, &error));
        QCOMPARE(project.parts, PresetParts{});
        QCOMPARE(project.streaming.destinations.size(), 1);
        QCOMPARE(project.streaming.destinations.first().server, QStringLiteral("rtmp://igreja.org/live"));
        QCOMPARE(project.streaming.destinations.first().quality, StreamDestination::Quality::Economy);
        QCOMPARE(project.streaming.reconnect, false);
        QCOMPARE(project.shortcuts.size(), 1);
        QVERIFY(project.shortcuts.first().presetScoped);
        QCOMPARE(project.outputs.multiview.layout, MultiviewSettings::Layout::Grid2x2);
        QCOMPARE(project.outputs.multiview.clock, false);
    }

    void versionOnePresetWithoutPartsUsesDefaults()
    {
        Project project;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(R"({"4clip": 1})", &project, &error));
        QCOMPARE(project.parts, PresetParts{});
        QVERIFY(project.streaming == StreamSettings{});
        QVERIFY(project.shortcuts.isEmpty());
        QVERIFY(project.outputs == OutputSettings{});
    }

    // Item da Programação com pedido ao plugin (hino da fila): volta igual; item comum não grava "cue".
    void rundownCueSurvivesSaveAndLoad()
    {
        Project original = makeDemoProject();
        const InputId input = original.inputs.first().id;
        RundownItem plain;
        plain.id = 1;
        plain.input = input;
        RundownItem withCue = plain;
        withCue.id = 2;
        withCue.cue = {QStringLiteral("meuhinario.cue"), {{QStringLiteral("hymn"), 123}}, QStringLiteral("hymn:123"),
                       QStringLiteral("Hino 15 · Castelo forte")};
        original.rundown.items = {plain, withCue};

        const QJsonArray items = rootOf(original).value(QStringLiteral("rundown")).toObject()
                                     .value(QStringLiteral("items")).toArray();
        QCOMPARE(items.size(), 2);
        QVERIFY(!items.at(0).toObject().contains(QStringLiteral("cue")));
        QVERIFY(items.at(1).toObject().contains(QStringLiteral("cue")));

        Project back;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(ProjectSerializer::toJson(original), &back, &error));
        QCOMPARE(back.rundown.items.size(), 2);
        QVERIFY(back.rundown.items.at(0).cue.isEmpty());
        const RundownCue &cue = back.rundown.items.at(1).cue;
        QCOMPARE(cue.action, withCue.cue.action);
        QCOMPARE(cue.key, withCue.cue.key);
        QCOMPARE(cue.label, withCue.cue.label);
        QCOMPARE(cue.params.value(QStringLiteral("hymn")).toInt(), 123);
    }

    // Presets de quando havia 4 canais: o overlay 4 abre desligado, e o OV4 dos itens da
    // Programação, dos gatilhos e dos atalhos do preset some sem derrubar o resto.
    void legacyFourthOverlayIsDroppedOnLoad()
    {
        Project original = makeDemoProject();
        const InputId logo = original.inputs.last().id;
        RundownItem item;
        item.id = 1;
        item.input = original.inputs.first().id;
        original.rundown.items = {item};
        QJsonObject root = rootOf(original);
        root.insert(QStringLiteral("overlays"), QJsonArray{NoInput, NoInput, NoInput, logo});
        root.insert(QStringLiteral("rundown"), withItemOverlays(root.value(QStringLiteral("rundown")).toObject(),
                                                                QJsonArray{NoInput, NoInput, NoInput, logo}));
        root.insert(QStringLiteral("inputs"),
                    withFirstInputTriggers(root.value(QStringLiteral("inputs")).toArray(), logo));
        root.insert(PresetParts::ShortcutsName, QJsonArray{overlayShortcut(4), overlayShortcut(3)});

        Project back;
        QString error;
        QVERIFY(ProjectSerializer::fromJson(QJsonDocument(root).toJson(), &back, &error));
        QCOMPARE(int(back.overlays.size()), OverlayChannelCount);
        QVERIFY(std::find(back.overlays.cbegin(), back.overlays.cend(), logo) == back.overlays.cend());
        const RundownOverlays &itemOverlays = back.rundown.items.constFirst().overlays;
        QVERIFY(std::find(itemOverlays.cbegin(), itemOverlays.cend(), logo) == itemOverlays.cend());
        const QList<Trigger> &triggers = back.inputs.constFirst().triggers;
        QCOMPARE(triggers.size(), 1);
        QCOMPARE(triggers.constFirst().channel, OverlayChannelCount - 1);
        QCOMPARE(back.shortcuts.size(), 1);
        QCOMPARE(back.shortcuts.constFirst().number, OverlayChannelCount);
    }

    void unknownPartNamesAreIgnored()
    {
        const PresetParts parts = PresetParts::fromNames({QStringLiteral("outputs"), QStringLiteral("webhooks")});
        QVERIFY(!parts.streaming);
        QVERIFY(!parts.shortcuts);
        QVERIFY(parts.outputs);
        QCOMPARE(parts.names(), QStringList{QStringLiteral("outputs")});
    }
};

QTEST_GUILESS_MAIN(TestProjectSerializer)
#include "tst_projectserializer.moc"
