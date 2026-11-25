#include "FakeEngine.h"
#include "InputModel.h"
#include "MissingMediaController.h"
#include "OverlayController.h"
#include "PresetFiles.h"
#include "PresetsController.h"
#include "SwitcherController.h"

#include <QDir>
#include <QFile>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

#include <memory>

using namespace fourclip;
using fourclip::test::FakeEngine;

namespace {

Input fileInput(InputId id, InputKind::Value kind, const QString &file)
{
    Input input;
    input.id = id;
    input.name = QStringLiteral("Input %1").arg(id);
    input.kind = kind;
    input.settings = {{QStringLiteral("file"), file}};
    return input;
}

QString fileOf(const Input &input)
{
    return input.settings.value(QStringLiteral("file")).toString();
}

} // namespace

// Localizar…: num preset da tela de presets (grava o .4clip na hora) e no projeto aberto.
class TestMissingMediaController : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> dir;
    std::unique_ptr<QSettings> settings;
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    std::unique_ptr<PresetsController> presets;
    std::unique_ptr<MissingMediaController> locator;
    QString mediaFolder;

    QString touch(const QString &relative)
    {
        const QString path = dir->filePath(relative);
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly))
            return {};
        file.write("x");
        return path;
    }
    QString gone(const QString &relative) const { return dir->filePath(relative); }
    QString preset() const { return dir->filePath(QStringLiteral("Culto.4clip")); }

    void savePreset(const QList<Input> &presetInputs)
    {
        Project project;
        project.name = QStringLiteral("Culto");
        project.inputs = presetInputs;
        QString error;
        QVERIFY(PresetFiles::save(preset(), project, &error));
    }

    Project loadPreset() const
    {
        Project project;
        QString error;
        PresetFiles::load(preset(), &project, &error);
        return project;
    }

private slots:
    void init()
    {
        dir = std::make_unique<QTemporaryDir>();
        settings = std::make_unique<QSettings>(dir->filePath(QStringLiteral("settings.ini")), QSettings::IniFormat);
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        switcher = new SwitcherController(engine, inputs, new TransitionsController(this), this);
        overlays = new OverlayController(engine, inputs, this);
        PresetsController::Hooks hooks{[this] {
                                           Project project;
                                           project.inputs = inputs->inputs();
                                           return project;
                                       },
                                       [this](const Project &project) { inputs->setInputs(project.inputs); },
                                       [](const QString &, const QString &) {}, {}};
        presets = std::make_unique<PresetsController>(PresetHistory(settings.get()), hooks);
        mediaFolder.clear();
        locator = std::make_unique<MissingMediaController>(
            MissingMediaController::Parts{engine, inputs, presets.get(), switcher, overlays,
                                          [this] { return mediaFolder; }});
    }

    void cleanup()
    {
        locator.reset();
        presets.reset();
        delete overlays;
        delete switcher;
        delete inputs;
        delete engine;
        settings.reset();
        dir.reset();
    }

    void locateInPresetRewritesTheFourclipAndFindsOthers()
    {
        savePreset({fileInput(1, InputKind::Video, gone(QStringLiteral("Antes/a.mp4"))),
                    fileInput(2, InputKind::Image, gone(QStringLiteral("Antes/logo.png"))),
                    fileInput(3, InputKind::Image, gone(QStringLiteral("Antes/sumiu.png")))});
        const QString video = touch(QStringLiteral("Pendrive/a.mp4"));
        const QString logo = touch(QStringLiteral("Pendrive/logo.png"));
        QCOMPARE(presets->missingFiles(preset()).size(), 3);
        QSignalSpy recent(presets.get(), &PresetsController::recentChanged);

        const QVariantMap result =
            locator->locateInPreset(preset(), gone(QStringLiteral("Antes/a.mp4")), QUrl::fromLocalFile(video));

        QCOMPARE(result.value(QStringLiteral("status")).toString(), QStringLiteral("found"));
        QCOMPARE(result.value(QStringLiteral("file")).toString(), video);
        QCOMPARE(result.value(QStringLiteral("others")).toInt(), 1);
        const Project saved = loadPreset();
        QCOMPARE(fileOf(saved.inputs.at(0)), video);
        QCOMPARE(fileOf(saved.inputs.at(1)), logo);
        QCOMPARE(presets->missingFiles(preset()).size(), 1);
        QCOMPARE(recent.size(), 1); // selo do cartão relido
    }

    void otherNameIsAcceptedOtherTypeAndMissingAreRefused()
    {
        savePreset({fileInput(1, InputKind::Video, gone(QStringLiteral("Antes/a.mp4")))});
        const QString renamed = touch(QStringLiteral("Novo/abertura-final.mov"));
        const QString image = touch(QStringLiteral("Novo/logo.png"));

        QCOMPARE(locator->locateInPreset(preset(), gone(QStringLiteral("Antes/a.mp4")), QUrl::fromLocalFile(image))
                     .value(QStringLiteral("status")).toString(),
                 QStringLiteral("otherType"));
        QCOMPARE(locator->locateInPreset(preset(), gone(QStringLiteral("Antes/a.mp4")),
                                         QUrl::fromLocalFile(gone(QStringLiteral("Novo/nada.mp4"))))
                     .value(QStringLiteral("status")).toString(),
                 QStringLiteral("missing"));
        QCOMPARE(fileOf(loadPreset().inputs.first()), gone(QStringLiteral("Antes/a.mp4"))); // intacto

        QCOMPARE(locator->locateInPreset(preset(), gone(QStringLiteral("Antes/a.mp4")), QUrl::fromLocalFile(renamed))
                     .value(QStringLiteral("status")).toString(),
                 QStringLiteral("otherName"));
        QCOMPARE(fileOf(loadPreset().inputs.first()), renamed);
    }

    void locatingTheOpenPresetAlsoChangesTheOpenInputs()
    {
        savePreset({fileInput(1, InputKind::Video, gone(QStringLiteral("Antes/a.mp4")))});
        QVERIFY(presets->openPreset(preset()));
        const QString video = touch(QStringLiteral("Novo/a.mp4"));

        locator->locateInPreset(preset(), gone(QStringLiteral("Antes/a.mp4")), QUrl::fromLocalFile(video));

        QCOMPARE(fileOf(*inputs->find(1)), video);
        QCOMPARE(engine->updatedInputs, QList<InputId>{1});
        QVERIFY(presets->save()); // salvar (ou o automático) não desfaz a troca
        QCOMPARE(fileOf(loadPreset().inputs.first()), video);
    }

    void unreadablePresetReportsFailure()
    {
        const QString video = touch(QStringLiteral("Novo/a.mp4"));
        QSignalSpy failed(locator.get(), &MissingMediaController::failed);
        const QVariantMap result = locator->locateInPreset(gone(QStringLiteral("nao-existe.4clip")),
                                                           QStringLiteral("/x/a.mp4"), QUrl::fromLocalFile(video));
        QCOMPARE(result.value(QStringLiteral("status")).toString(), QStringLiteral("failed"));
        QCOMPARE(failed.size(), 1);
    }

    void locateInProjectRecreatesOnlyChangedSources()
    {
        const QString old = gone(QStringLiteral("Antes/a.mp4"));
        Input list;
        list.id = 3;
        list.kind = InputKind::List;
        list.settings = {{QStringLiteral("items"), QVariantList{QVariantMap{{QStringLiteral("file"), old}}}}};
        inputs->setInputs({fileInput(1, InputKind::Video, old), fileInput(2, InputKind::Camera, QString()), list});
        QCOMPARE(inputs->data(inputs->index(0), InputModel::MissingFilesRole).toInt(), 1);
        const QString video = touch(QStringLiteral("Novo/a.mp4"));

        const QVariantMap result = locator->locateInProject(old, QUrl::fromLocalFile(video));

        QCOMPARE(result.value(QStringLiteral("status")).toString(), QStringLiteral("found"));
        QCOMPARE(engine->updatedInputs, (QList<InputId>{1, 3}));
        QCOMPARE(fileOf(*inputs->find(1)), video);
        QCOMPARE(inputs->data(inputs->index(0), InputModel::MissingFilesRole).toInt(), 0);
        QCOMPARE(inputs->data(inputs->index(2), InputModel::MissingFilesRole).toInt(), 0);
    }

    // A Lista no ar não é recriada (voltaria ao primeiro item): a fonte nova entra quando ela
    // sai do ar. O input fora do ar muda na hora.
    void locateInProjectWaitsForOnAirInputs()
    {
        const QString old = gone(QStringLiteral("Antes/a.mp4"));
        Input list;
        list.id = 3;
        list.kind = InputKind::List;
        list.settings = {{QStringLiteral("items"), QVariantList{QVariantMap{{QStringLiteral("file"), old}},
                                                                QVariantMap{{QStringLiteral("file"), touch(QStringLiteral("b.png"))}}}}};
        inputs->setInputs({fileInput(1, InputKind::Video, old), fileInput(2, InputKind::Image, old), list});
        switcher->cutDirect(3);
        overlays->toggle(0, 2);
        const QString video = touch(QStringLiteral("Novo/a.mp4"));

        const QVariantMap result = locator->locateInProject(old, QUrl::fromLocalFile(video));

        QCOMPARE(result.value(QStringLiteral("waiting")).toInt(), 2);
        QCOMPARE(engine->updatedInputs, QList<InputId>{1});
        QCOMPARE(inputs->data(inputs->index(2), InputModel::MissingFilesRole).toInt(), 0); // o modelo já mudou
        switcher->cutDirect(1);
        QCOMPARE(engine->updatedInputs, (QList<InputId>{1, 3}));
        overlays->clear(0);
        QCOMPARE(engine->updatedInputs, (QList<InputId>{1, 3, 2}));
    }

    // O aviso estava velho (o arquivo já foi trocado por outro caminho): nada muda.
    void locateInProjectRefusesAFileNoInputUses()
    {
        inputs->setInputs({fileInput(1, InputKind::Video, gone(QStringLiteral("Antes/a.mp4")))});
        const QString video = touch(QStringLiteral("Novo/a.mp4"));
        const QVariantMap result =
            locator->locateInProject(gone(QStringLiteral("Outro/a.mp4")), QUrl::fromLocalFile(video));
        QCOMPARE(result.value(QStringLiteral("status")).toString(), QStringLiteral("notUsed"));
        QVERIFY(engine->updatedInputs.isEmpty());
        QCOMPARE(fileOf(*inputs->find(1)), gone(QStringLiteral("Antes/a.mp4")));
    }

    void locateWithAnotherNameRenamesTheDetail()
    {
        Input image = fileInput(1, InputKind::Image, gone(QStringLiteral("Antes/logo.png")));
        image.detail = QStringLiteral("Imagem · logo.png");
        inputs->setInputs({image});
        const QString renamed = touch(QStringLiteral("Novo/logo-nova.png"));
        locator->locateInProject(gone(QStringLiteral("Antes/logo.png")), QUrl::fromLocalFile(renamed));
        QCOMPARE(inputs->find(1)->detail, QStringLiteral("Imagem · logo-nova.png"));
    }

    void locateInProjectRefusesWrongType()
    {
        const QString old = gone(QStringLiteral("Antes/a.mp4"));
        inputs->setInputs({fileInput(1, InputKind::Video, old)});
        const QString pdf = touch(QStringLiteral("Novo/a.pdf"));
        QCOMPARE(locator->locateInProject(old, QUrl::fromLocalFile(pdf)).value(QStringLiteral("status")).toString(),
                 QStringLiteral("otherType"));
        QVERIFY(engine->updatedInputs.isEmpty());
        QCOMPARE(fileOf(*inputs->find(1)), old);
    }

    void missingOfListsOnlyAbsentFiles()
    {
        const QString present = touch(QStringLiteral("a.png"));
        Input list;
        list.id = 5;
        list.kind = InputKind::List;
        list.settings = {{QStringLiteral("items"), QVariantList{QVariantMap{{QStringLiteral("file"), present}},
                                                                QVariantMap{{QStringLiteral("file"), gone(QStringLiteral("m/b.mp4"))}}}}};
        inputs->setInputs({list});
        const QVariantList missing = locator->missingOf(5);
        QCOMPARE(missing.size(), 1);
        QCOMPARE(missing.first().toMap().value(QStringLiteral("fileName")).toString(), QStringLiteral("b.mp4"));
        QCOMPARE(missing.first().toMap().value(QStringLiteral("folder")).toString(), gone(QStringLiteral("m")));
        QVERIFY(locator->missingOf(99).isEmpty());
    }

    void startFolderPrefersTheMediaFolder()
    {
        QCOMPARE(locator->startFolder(preset()), QUrl::fromLocalFile(dir->path()));
        mediaFolder = dir->filePath(QStringLiteral("nao-existe"));
        QCOMPARE(locator->startFolder(preset()), QUrl::fromLocalFile(dir->path()));
        mediaFolder = dir->filePath(QStringLiteral("Midias"));
        QDir().mkpath(mediaFolder);
        QCOMPARE(locator->startFolder(preset()), QUrl::fromLocalFile(mediaFolder));
    }
};

QTEST_MAIN(TestMissingMediaController)
#include "tst_missingmediacontroller.moc"
