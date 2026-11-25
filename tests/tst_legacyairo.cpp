#include "DemoProject.h"
#include "LegacyAiroData.h"
#include "MemorySecretStore.h"
#include "MigratingSecretStore.h"
#include "PresetFiles.h"
#include "ProjectSerializer.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;

// O que as 0.1.x (quando o app se chamava Airo) gravaram continua abrindo no 4clip: presets .airo
// com a chave "airo", configurações, pasta de dados e segredos do cofre.
class TestLegacyAiro : public QObject
{
    Q_OBJECT

private:
    // Um preset como a 0.1.x gravava: a versão do formato na chave "airo".
    static QByteArray legacyPresetJson()
    {
        QJsonObject root = QJsonDocument::fromJson(ProjectSerializer::toJson(makeDemoProject())).object();
        root.insert(QStringLiteral("airo"), root.take(QLatin1String(ProjectSerializer::FormatKey)));
        return QJsonDocument(root).toJson();
    }

    static void writeFile(const QString &path, const QByteArray &bytes)
    {
        QVERIFY(QDir().mkpath(QFileInfo(path).absolutePath()));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(bytes);
    }

private slots:
    void savesWithTheNewFormatKey()
    {
        const QJsonObject root = QJsonDocument::fromJson(ProjectSerializer::toJson(makeDemoProject())).object();
        QCOMPARE(root.value(QStringLiteral("4clip")).toInt(), ProjectSerializer::CurrentVersion);
        QVERIFY(!root.contains(QStringLiteral("airo")));
    }

    void readsPresetsSavedByAiro()
    {
        Project project;
        QString error;
        QVERIFY2(ProjectSerializer::fromJson(legacyPresetJson(), &project, &error), qPrintable(error));
        QCOMPARE(project.inputs.size(), makeDemoProject().inputs.size());
    }

    void refusesLegacyPresetsFromANewerFormat()
    {
        QJsonObject root = QJsonDocument::fromJson(legacyPresetJson()).object();
        root.insert(QStringLiteral("airo"), ProjectSerializer::CurrentVersion + 1);
        Project project;
        QString error;
        QVERIFY(!ProjectSerializer::fromJson(QJsonDocument(root).toJson(), &project, &error));
    }

    void opensAndRelocatesAiroFiles()
    {
        QTemporaryDir dir;
        const QString path = dir.filePath(QStringLiteral("Culto.airo"));
        writeFile(path, legacyPresetJson());
        Project project;
        QString error;
        QVERIFY2(PresetFiles::load(path, &project, &error), qPrintable(error));
        QVERIFY2(PresetFiles::relocate(path, {}, &error), qPrintable(error));
        QVERIFY(PresetFiles::summarize(path).has_value());
    }

    void suggestsTheNewExtension()
    {
        QCOMPARE(PresetFiles::suggestedPath(QStringLiteral("/p"), QStringLiteral("Culto")), QStringLiteral("/p/Culto.4clip"));
    }

    void copiesSettingsOnlyIntoEmptySettings()
    {
        QTemporaryDir dir;
        QSettings legacy(dir.filePath(QStringLiteral("airo.ini")), QSettings::IniFormat);
        legacy.setValue(QStringLiteral("language/code"), QStringLiteral("en"));
        QSettings fresh(dir.filePath(QStringLiteral("novo.ini")), QSettings::IniFormat);
        QVERIFY(LegacyAiroData::migrateSettings(legacy, fresh));
        QCOMPARE(fresh.value(QStringLiteral("language/code")).toString(), QStringLiteral("en"));

        QSettings used(dir.filePath(QStringLiteral("usado.ini")), QSettings::IniFormat);
        used.setValue(QStringLiteral("language/code"), QStringLiteral("pt_BR"));
        QVERIFY(!LegacyAiroData::migrateSettings(legacy, used));
        QCOMPARE(used.value(QStringLiteral("language/code")).toString(), QStringLiteral("pt_BR"));
    }

    void copiesTheDataFolderOnce()
    {
        QTemporaryDir dir;
        const QString legacy = dir.filePath(QStringLiteral("Airo/Airo"));
        const QString current = dir.filePath(QStringLiteral("4clip/4clip"));
        writeFile(legacy + QStringLiteral("/plugins/io.exemplo/dados.json"), "{}");
        QVERIFY(LegacyAiroData::migrateFolder(legacy, current));
        QVERIFY(QFile::exists(current + QStringLiteral("/plugins/io.exemplo/dados.json")));
        QVERIFY(QFile::exists(legacy + QStringLiteral("/plugins/io.exemplo/dados.json")));
        QVERIFY(!LegacyAiroData::migrateFolder(legacy, current));
        QVERIFY(!LegacyAiroData::migrateFolder(dir.filePath(QStringLiteral("nada")), dir.filePath(QStringLiteral("x"))));
    }

    void findsTheLegacyDataFolder()
    {
        // Caminho absoluto de verdade (no Windows, com a letra do disco).
        const QString base = QDir(QDir::tempPath()).absoluteFilePath(QStringLiteral("Application Support"));
        QCOMPARE(LegacyAiroData::legacyDataFolder(base + QStringLiteral("/4clip/4clip")), base + QStringLiteral("/Airo/Airo"));
    }

    void bringsSecretsFromTheLegacyStore()
    {
        auto current = std::make_unique<MemorySecretStore>();
        auto legacy = std::make_unique<MemorySecretStore>();
        MemorySecretStore *currentView = current.get();
        legacy->write(QStringLiteral("stream/1"), QStringLiteral("chave-antiga"));
        legacy->write(QStringLiteral("stream/2"), QStringLiteral("perdeu"));
        current->write(QStringLiteral("stream/2"), QStringLiteral("venceu"));
        MigratingSecretStore store(std::move(current), std::move(legacy));

        QCOMPARE(store.read(QStringLiteral("stream/1")), QStringLiteral("chave-antiga"));
        QCOMPARE(currentView->read(QStringLiteral("stream/1")), QStringLiteral("chave-antiga"));
        QCOMPARE(store.read(QStringLiteral("stream/2")), QStringLiteral("venceu"));
        QCOMPARE(store.lookup(QStringLiteral("nada")).status, SecretStore::Lookup::Status::Missing);

        store.remove(QStringLiteral("stream/1"));
        QCOMPARE(store.lookup(QStringLiteral("stream/1")).status, SecretStore::Lookup::Status::Missing);
    }
};

QTEST_GUILESS_MAIN(TestLegacyAiro)
#include "tst_legacyairo.moc"
