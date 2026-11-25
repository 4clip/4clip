#include "ApiJson.h"
#include "ApiSamples.h"
#include "LibraryStore.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip::meuhinario;

namespace {

Hymn hymn(int id, int hymnalId, const QDateTime &updatedAt = QDateTime(QDate(2026, 1, 1), QTime(0, 0), QTimeZone::UTC))
{
    Hymn h = ApiJson::hymnFromJson(samples::hymnJson(id, id, hymnalId, QStringLiteral("Hino %1").arg(id)));
    h.updatedAt = updatedAt;
    return h;
}

PresentationSetting setting(int id, bool hasImage)
{
    return ApiJson::settingFromJson(samples::settingJson(id, hasImage));
}

Hymnal hymnal(int id)
{
    return ApiJson::hymnalFromJson(samples::hymnalJson(id, QStringLiteral("Hinário %1").arg(id)));
}

HymnalPackage package(int hymnalId, const QList<Hymn> &hymns)
{
    HymnalPackage p;
    p.hymnal = hymnal(hymnalId);
    p.hymnal.hymnCount = int(hymns.size());
    p.hymns = hymns;
    p.checksum = QStringLiteral("sum-%1").arg(hymnalId);
    p.updatedAt = QDateTime(QDate(2026, 3, 1), QTime(0, 0), QTimeZone::UTC);
    p.generatedAt = p.updatedAt;
    return p;
}

QByteArray readAll(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

} // namespace

class TestLibraryStore : public QObject
{
    Q_OBJECT

private slots:
    void emptyStore()
    {
        QTemporaryDir dir;
        LibraryStore store(dir.path());
        QVERIFY(!store.account());
        QVERIFY(store.settings().isEmpty());
        QVERIFY(store.hymnals().isEmpty());
        QVERIFY(store.allHymns().isEmpty());
        QCOMPARE(store.diskUsageBytes(), 0);
    }

    void accountNeverStoresToken()
    {
        QTemporaryDir dir;
        LibraryStore store(dir.path());
        QVERIFY(store.saveAccount({7, QStringLiteral("Ana"), QStringLiteral("ana@example.com")}));
        QCOMPARE(store.account()->email, QStringLiteral("ana@example.com"));
        const QByteArray file = readAll(dir.filePath(QStringLiteral("account.json")));
        QVERIFY(file.contains("Ana"));
        QVERIFY(!file.contains("token"));
    }

    void settingsWithImages()
    {
        QTemporaryDir dir;
        LibraryStore store(dir.path());
        QVERIFY(store.saveSettings({setting(1, true), setting(2, false)}));
        QVERIFY(store.saveImage(1, {samples::pngBytes(), QStringLiteral("png")}));
        QVERIFY(!store.saveImage(1, {QByteArray("x"), QStringLiteral("exe")}));

        const QList<PresentationSetting> settings = store.settings();
        QCOMPARE(settings.size(), 2);
        QVERIFY(settings.at(0).backgroundImageFile.endsWith(QStringLiteral("images/1.png")));
        QVERIFY(settings.at(1).backgroundImageFile.isEmpty());
        QCOMPARE(readAll(settings.at(0).backgroundImageFile), samples::pngBytes());
    }

    void newImageReplacesOtherExtension()
    {
        QTemporaryDir dir;
        LibraryStore store(dir.path());
        QVERIFY(store.saveImage(1, {samples::pngBytes(), QStringLiteral("png")}));
        QVERIFY(store.saveImage(1, {QByteArray("\xff\xd8\xff", 3), QStringLiteral("jpg")}));
        QVERIFY(store.imageFile(1).endsWith(QStringLiteral("1.jpg")));
        QCOMPARE(QDir(dir.filePath(QStringLiteral("images"))).entryList(QDir::Files).size(), 1);
    }

    // Sumiu da conta: fica marcada, com imagem, para o input que a usa não mudar no ar.
    void removedSettingStaysAsCopyWithImage()
    {
        QTemporaryDir dir;
        LibraryStore store(dir.path());
        store.saveSettings({setting(1, true), setting(2, true)});
        store.saveImage(1, {samples::pngBytes(), QStringLiteral("png")});
        store.saveImage(2, {samples::pngBytes(), QStringLiteral("png")});
        QVERIFY(store.saveSettings({setting(2, false)}));

        const QList<PresentationSetting> settings = store.settings();
        QCOMPARE(settings.size(), 2);
        QCOMPARE(settings.at(0).id, 2);
        QVERIFY(!settings.at(0).removed);
        QVERIFY(store.imageFile(2).isEmpty()); // continua na conta, mas sem fundo
        QCOMPARE(settings.at(1).id, 1);
        QVERIFY(settings.at(1).removed);
        QCOMPARE(readAll(settings.at(1).backgroundImageFile), samples::pngBytes());
    }

    void returningSettingLosesTheMark()
    {
        QTemporaryDir dir;
        LibraryStore store(dir.path());
        store.saveSettings({setting(1, true), setting(2, false)});
        store.saveImage(1, {samples::pngBytes(), QStringLiteral("png")});
        store.saveSettings({setting(2, false)});
        store.saveSettings({setting(2, false)}); // continua removida em outra rodada
        QVERIFY(store.settings().at(1).removed);

        QVERIFY(store.saveSettings({setting(1, true), setting(2, false)}));
        const QList<PresentationSetting> settings = store.settings();
        QCOMPARE(settings.size(), 2);
        QVERIFY(!settings.at(0).removed);
        QVERIFY(!settings.at(1).removed);
        QVERIFY(!store.imageFile(1).isEmpty());
    }

    void offlineFlagSurvivesNewList()
    {
        QTemporaryDir dir;
        LibraryStore store(dir.path());
        store.saveHymnals({hymnal(1), hymnal(2)});
        QVERIFY(store.setOffline(2, true));
        QVERIFY(!store.setOffline(99, true));
        store.saveHymnals({hymnal(1), hymnal(2), hymnal(3)});
        QVERIFY(store.isOffline(2));
        QVERIFY(!store.isOffline(1));
        QCOMPARE(store.offlineHymnalIds(), QList<int>{2});
        QCOMPARE(store.hymnals().size(), 3);
    }

    void packagesOnlyForOfflineHymnals()
    {
        QTemporaryDir dir;
        LibraryStore store(dir.path());
        store.saveHymnals({hymnal(1)});
        QVERIFY(!store.savePackage(package(1, {hymn(10, 1)})));
        store.setOffline(1, true);
        QVERIFY(store.savePackage(package(1, {hymn(10, 1), hymn(11, 1)})));
        QCOMPARE(store.package(1)->hymns.size(), 2);
        QCOMPARE(store.package(1)->checksum, QStringLiteral("sum-1"));

        QVERIFY(store.setOffline(1, false));
        QVERIFY(!store.package(1));
    }

    void vanishedHymnalLosesPackage()
    {
        QTemporaryDir dir;
        LibraryStore store(dir.path());
        store.saveHymnals({hymnal(1), hymnal(2)});
        store.setOffline(1, true);
        store.savePackage(package(1, {hymn(10, 1)}));
        store.saveHymnals({hymnal(2)});
        QVERIFY(!store.package(1));
        QVERIFY(!store.isOffline(1));
    }

    void looseHymns()
    {
        QTemporaryDir dir;
        LibraryStore store(dir.path());
        QVERIFY(store.upsertHymn(hymn(5, 1)));
        Hymn edited = hymn(5, 1);
        edited.name = QStringLiteral("Editado");
        QVERIFY(store.upsertHymn(edited));
        QVERIFY(store.upsertHymn(hymn(6, 2)));
        QCOMPARE(store.looseHymns().size(), 2);
        QCOMPARE(store.hymn(5)->name, QStringLiteral("Editado"));
        QVERIFY(store.removeHymn(6));
        QVERIFY(!store.removeHymn(6));
        QVERIFY(!store.hymn(6));
    }

    void allHymnsKeepsNewestCopy()
    {
        QTemporaryDir dir;
        LibraryStore store(dir.path());
        const QDateTime old(QDate(2026, 1, 1), QTime(0, 0), QTimeZone::UTC);
        store.saveHymnals({hymnal(1)});
        store.setOffline(1, true);
        store.savePackage(package(1, {hymn(10, 1, old), hymn(11, 1, old)}));
        Hymn newer = hymn(10, 1, old.addDays(1));
        newer.name = QStringLiteral("Nova versão");
        store.upsertHymn(newer);
        store.upsertHymn(hymn(20, 2));

        QCOMPARE(store.allHymns().size(), 3);
        QCOMPARE(store.hymn(10)->name, QStringLiteral("Nova versão"));
        QCOMPARE(store.hymnsOf(1).size(), 2);
        QCOMPARE(store.hymnsOf(2).size(), 1);
    }

    void corruptFileReadsAsEmpty()
    {
        QTemporaryDir dir;
        QFile file(dir.filePath(QStringLiteral("hymns.json")));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("{ not json");
        file.close();
        LibraryStore store(dir.path());
        QVERIFY(store.looseHymns().isEmpty());
        QVERIFY(store.upsertHymn(hymn(1, 1)));
        QCOMPARE(store.looseHymns().size(), 1);
    }

    void clearRemovesOnlyStoreFiles()
    {
        QTemporaryDir dir;
        LibraryStore store(dir.path());
        store.saveAccount({1, QStringLiteral("A"), QString()});
        store.saveSettings({setting(1, true)});
        store.saveImage(1, {samples::pngBytes(), QStringLiteral("png")});
        store.saveHymnals({hymnal(1)});
        store.setOffline(1, true);
        store.savePackage(package(1, {hymn(10, 1)}));
        store.upsertHymn(hymn(20, 2));
        QFile other(dir.filePath(QStringLiteral("outro.txt")));
        QVERIFY(other.open(QIODevice::WriteOnly));
        other.write("fica");
        other.close();
        QVERIFY(store.diskUsageBytes() > 4);

        QVERIFY(store.clear());
        QVERIFY(!store.account());
        QVERIFY(store.settings().isEmpty());
        QVERIFY(store.allHymns().isEmpty());
        QCOMPARE(store.diskUsageBytes(), 4);
        QVERIFY(QFile::exists(other.fileName()));
    }
};

QTEST_GUILESS_MAIN(TestLibraryStore)
#include "tst_mh_librarystore.moc"
