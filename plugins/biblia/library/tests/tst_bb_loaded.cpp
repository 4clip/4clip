#include "BibleSamples.h"
#include "BibleStore.h"
#include "LoadedVersions.h"

#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip::biblia;

namespace {

void installMini(BibleStore &store)
{
    const QByteArray bytes = samples::miniBytes();
    const DownloadedPackage package{bytes, PackageReader::read(bytes).value_or(BiblePackage()),
        QString::fromLatin1(samples::sha256Hex(bytes)), QString()};
    QVERIFY(store.install(package, QStringLiteral("sum-1")));
}

} // namespace

class LoadedTest : public QObject
{
    Q_OBJECT

private slots:
    void loadsOnceInTheBackground()
    {
        QTemporaryDir dir;
        BibleStore store(dir.path());
        installMini(store);
        LoadedVersions versions(&store);
        QSignalSpy loaded(&versions, &LoadedVersions::loaded);
        QSignalSpy failed(&versions, &LoadedVersions::failed);
        versions.load(QStringLiteral("mini"));
        versions.load(QStringLiteral("mini")); // já carregando: ignorado
        QVERIFY(versions.isLoading(QStringLiteral("mini")));
        QVERIFY(!versions.get(QStringLiteral("mini"))); // antes do fim
        QVERIFY(loaded.wait());
        QCOMPARE(loaded.size(), 1);
        QCOMPARE(loaded.first().first().toString(), QStringLiteral("mini"));
        QVERIFY(!versions.isLoading(QStringLiteral("mini")));
        const auto version = versions.get(QStringLiteral("mini"));
        QVERIFY(version);
        QCOMPARE(version->package.version().abbreviation, QStringLiteral("BT"));
        QCOMPARE(version->search.find(QStringLiteral("versiculo combinado")).hits.size(), 1);
        versions.load(QStringLiteral("mini")); // já carregada: nada
        QTest::qWait(50);
        QCOMPARE(loaded.size(), 1);
        QCOMPARE(failed.size(), 0);
    }

    void corruptedPackageFails()
    {
        QTemporaryDir dir;
        BibleStore store(dir.path());
        installMini(store);
        QByteArray tampered = samples::miniBytes();
        tampered.replace(QByteArrayLiteral("Texto 1]"), QByteArrayLiteral("Texto X]"));
        QFile file(store.packagePath(QStringLiteral("mini")));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(tampered);
        file.close();
        LoadedVersions versions(&store);
        QSignalSpy loaded(&versions, &LoadedVersions::loaded);
        QSignalSpy failed(&versions, &LoadedVersions::failed);
        versions.load(QStringLiteral("mini"));
        QVERIFY(failed.wait());
        QCOMPARE(failed.size(), 1);
        QCOMPARE(loaded.size(), 0);
        QVERIFY(!versions.get(QStringLiteral("mini")));
    }

    void notInstalledFails()
    {
        QTemporaryDir dir;
        BibleStore store(dir.path());
        LoadedVersions versions(&store);
        QSignalSpy failed(&versions, &LoadedVersions::failed);
        versions.load(QStringLiteral("nenhuma"));
        QVERIFY(failed.wait());
        QCOMPARE(failed.first().first().toString(), QStringLiteral("nenhuma"));
    }

    void forgetDropsTheVersionAndAnyLoadInProgress()
    {
        QTemporaryDir dir;
        BibleStore store(dir.path());
        installMini(store);
        LoadedVersions versions(&store);
        QSignalSpy loaded(&versions, &LoadedVersions::loaded);
        versions.load(QStringLiteral("mini"));
        versions.forget(QStringLiteral("mini"));
        QVERIFY(!versions.isLoading(QStringLiteral("mini")));
        QVERIFY(!loaded.wait(300)); // o resultado da carga esquecida é descartado
        versions.load(QStringLiteral("mini"));
        QVERIFY(loaded.wait());
        QVERIFY(versions.get(QStringLiteral("mini")));
        versions.forget(QStringLiteral("mini"));
        QVERIFY(!versions.get(QStringLiteral("mini")));
    }
};

QTEST_GUILESS_MAIN(LoadedTest)
#include "tst_bb_loaded.moc"
