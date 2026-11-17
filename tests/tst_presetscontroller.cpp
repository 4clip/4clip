#include "DemoProject.h"
#include "PresetFiles.h"
#include "PresetsController.h"

#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace take;

// Presets: salvar, abrir, recentes, abrir ao iniciar. O "App" aqui são três funções.
class TestPresetsController : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> dir;
    std::unique_ptr<QSettings> settings;
    std::unique_ptr<PresetsController> presets;
    Project current;
    QList<Project> opened;

    QString path(const QString &name) const { return dir->filePath(name + QStringLiteral(".take")); }

    void makeController()
    {
        PresetsController::Hooks hooks{
            [this] { return current; },
            [this](const Project &project) {
                opened.append(project);
                current = project;
            },
            [this](const QString &name, const QString &description) {
                current.name = name;
                current.description = description;
            }};
        presets = std::make_unique<PresetsController>(PresetHistory(settings.get()), hooks);
    }

private slots:
    void init()
    {
        dir = std::make_unique<QTemporaryDir>();
        settings = std::make_unique<QSettings>(dir->filePath(QStringLiteral("settings.ini")), QSettings::IniFormat);
        current = makeDemoProject();
        opened.clear();
        makeController();
    }

    void cleanup()
    {
        presets.reset();
        settings.reset();
        dir.reset();
    }

    void saveWithoutFileAsksForSaveAs()
    {
        QVERIFY(!presets->save());
        QVERIFY(presets->currentPath().isEmpty());
    }

    void saveAsWritesRenamesAndRemembers()
    {
        const QString file = path(QStringLiteral("domingo"));
        QVERIFY(presets->saveAs(file, QStringLiteral("  Culto de domingo  "), QStringLiteral("Manhã")));

        QCOMPARE(presets->currentPath(), file);
        QCOMPARE(current.name, QStringLiteral("Culto de domingo"));
        QCOMPARE(current.description, QStringLiteral("Manhã"));
        const auto summary = PresetFiles::summarize(file);
        QVERIFY(summary.has_value());
        QCOMPARE(summary->name, QStringLiteral("Culto de domingo"));
        QCOMPARE(summary->inputCount, int(current.inputs.size()));
        QCOMPARE(presets->recent().first().toMap().value(QStringLiteral("path")).toString(), file);
    }

    void saveGoesToTheCurrentFile()
    {
        const QString file = path(QStringLiteral("a"));
        QVERIFY(presets->saveAs(file, QStringLiteral("A"), {}));
        current.inputs.removeLast();
        QVERIFY(presets->save());
        QCOMPARE(PresetFiles::summarize(file)->inputCount, int(current.inputs.size()));
    }

    void openLoadsTheProjectAndMovesItToTop()
    {
        QVERIFY(presets->saveAs(path(QStringLiteral("a")), QStringLiteral("A"), {}));
        QVERIFY(presets->saveAs(path(QStringLiteral("b")), QStringLiteral("B"), {}));

        QVERIFY(presets->openPreset(path(QStringLiteral("a"))));

        QCOMPARE(opened.size(), 1);
        QCOMPARE(opened.first().name, QStringLiteral("A"));
        QCOMPARE(presets->currentPath(), path(QStringLiteral("a")));
        QCOMPARE(presets->recent().first().toMap().value(QStringLiteral("name")).toString(), QStringLiteral("A"));
        QCOMPARE(presets->recent().size(), 2);
    }

    void openingABrokenFileFailsAndKeepsTheProject()
    {
        QFile broken(path(QStringLiteral("broken")));
        QVERIFY(broken.open(QIODevice::WriteOnly));
        broken.write("não é preset");
        broken.close();
        QSignalSpy failed(presets.get(), &PresetsController::failed);

        QVERIFY(!presets->openPreset(broken.fileName()));

        QCOMPARE(failed.size(), 1);
        QVERIFY(opened.isEmpty());
        QVERIFY(presets->currentPath().isEmpty());
    }

    void recentKeepsAtMostTwelve()
    {
        for (int i = 0; i < PresetHistory::MaxRecent + 3; ++i)
            QVERIFY(presets->saveAs(path(QString::number(i)), QString::number(i), {}));
        QCOMPARE(presets->recent().size(), PresetHistory::MaxRecent);
    }

    void autoOpenOpensAtStartup()
    {
        const QString file = path(QStringLiteral("fixo"));
        QVERIFY(presets->saveAs(file, QStringLiteral("Fixo"), {}));
        presets->setAutoOpen(file, true);
        QVERIFY(presets->recent().first().toMap().value(QStringLiteral("autoOpen")).toBool());

        makeController(); // como se o app abrisse de novo
        QVERIFY(presets->openAtStartup());
        QCOMPARE(opened.last().name, QStringLiteral("Fixo"));
        QCOMPARE(presets->currentPath(), file);
    }

    void startupWithoutAutoOpenDoesNothing()
    {
        QVERIFY(!presets->openAtStartup());
        QVERIFY(opened.isEmpty());
    }

    void forgettingTheAutoOpenPresetTurnsItOff()
    {
        const QString file = path(QStringLiteral("fixo"));
        QVERIFY(presets->saveAs(file, QStringLiteral("Fixo"), {}));
        presets->setAutoOpen(file, true);
        presets->forget(file);
        QVERIFY(presets->recent().isEmpty());
        QVERIFY(!presets->openAtStartup());
    }

    void newFromTemplateStartsWithoutFile()
    {
        QVERIFY(presets->saveAs(path(QStringLiteral("a")), QStringLiteral("A"), {}));
        presets->newFromTemplate(QStringLiteral("empty"));
        QVERIFY(presets->currentPath().isEmpty());
        QVERIFY(opened.last().inputs.isEmpty());
    }

    void suggestedPathCleansTheName()
    {
        const QString suggested = presets->suggestedPath(dir->path(), QStringLiteral("Culto: 10/11"));
        QVERIFY(suggested.endsWith(QStringLiteral("Culto 10 11.take")));
    }
};

QTEST_GUILESS_MAIN(TestPresetsController)
#include "tst_presetscontroller.moc"
