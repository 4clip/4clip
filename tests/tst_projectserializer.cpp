#include "DemoProject.h"
#include "MissingMedia.h"
#include "ProjectSerializer.h"
#include "ProjectTemplates.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>

using namespace take;

// Arquivo .take: ida e volta sem perder nada, versões, tipos desconhecidos e mídias faltando.
class TestProjectSerializer : public QObject
{
    Q_OBJECT

private:
    static Project richProject()
    {
        Project project = makeDemoProject();
        project.description = QStringLiteral("Domingo de manhã");
        Input &camera = project.inputs[0];
        camera.image.contrast = 1.3;
        camera.image.chroma.enabled = true;
        camera.placement = {0.5, 0.2, -0.1, 10.0, {1, 2, 3, 4}};
        camera.audio = {3.0, 80, true, true};
        camera.layers = {{9, {}}};
        camera.triggers = {{Trigger::When::OnAir, Trigger::Action::OverlayIn, 1, 9, {}, {}}};
        camera.settings.insert(QStringLiteral("items"),
                               QVariantList{QVariantMap{{QStringLiteral("file"), QStringLiteral("/a.png")},
                                                        {QStringLiteral("seconds"), 8}}});
        return project;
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
            QCOMPARE(b.slide.title, a.slide.title);
            QCOMPARE(b.groups, a.groups);
            QCOMPARE(b.muted, a.muted);
            QCOMPARE(b.image, a.image);
            QCOMPARE(b.placement, a.placement);
            QCOMPARE(b.audio, a.audio);
            QCOMPARE(b.layers, a.layers);
            QCOMPARE(b.triggers, a.triggers);
        }
        QCOMPARE(back.inputs.first().settings.value(QStringLiteral("items")).toList().size(), 1);
    }

    void kindIsWrittenByName()
    {
        const QJsonObject root = QJsonDocument::fromJson(ProjectSerializer::toJson(makeDemoProject())).object();
        QCOMPARE(root.value(QStringLiteral("take")).toInt(), ProjectSerializer::CurrentVersion);
        const QJsonObject first = root.value(QStringLiteral("inputs")).toArray().first().toObject();
        QCOMPARE(first.value(QStringLiteral("kind")).toString(), QStringLiteral("Camera"));
    }

    void unknownKindIsSkippedWithWarning()
    {
        const QByteArray json = R"({"take": 1, "name": "X", "inputs": [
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
        QVERIFY(!ProjectSerializer::fromJson(R"({"take": 99})", &project, &error));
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
        QVERIFY(ProjectSerializer::fromJson(R"({"take": 1})", &project, &error));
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

    void everyTemplateCreatesAProject()
    {
        for (const ProjectTemplate &model : ProjectTemplates::all()) {
            const Project project = ProjectTemplates::create(model.key);
            QVERIFY2(!project.name.isEmpty(), qPrintable(model.key));
            QVERIFY2(!project.audioChannels.isEmpty(), qPrintable(model.key));
        }
        QVERIFY(ProjectTemplates::create(QStringLiteral("empty")).inputs.isEmpty());
        QCOMPARE(ProjectTemplates::create(QStringLiteral("nope")).inputs.size(), 0);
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
};

QTEST_GUILESS_MAIN(TestProjectSerializer)
#include "tst_projectserializer.moc"
