#include "BibleSamples.h"
#include "BibleStore.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip::biblia;

namespace {

DownloadedPackage downloaded(const QByteArray &bytes, const QString &etag = QString())
{
    return {bytes, PackageReader::read(bytes).value_or(BiblePackage()), QString::fromLatin1(samples::sha256Hex(bytes)),
        etag};
}

// O pacote mini com outra revisão (outro conteúdo, mesmo id).
QByteArray revisedMini()
{
    QJsonObject root = samples::miniJson();
    QJsonObject version = root.value(QLatin1String("version")).toObject();
    version.insert(QLatin1String("revision"), QStringLiteral("2"));
    root.insert(QLatin1String("version"), version);
    return samples::toBytes(root);
}

bool appendTo(const QString &path, const QByteArray &bytes)
{
    QFile file(path);
    if (!file.open(QIODevice::Append))
        return false;
    return file.write(bytes) == bytes.size();
}

} // namespace

class StoreTest : public QObject
{
    Q_OBJECT

private slots:
    void installsAndReadsBack()
    {
        QTemporaryDir dir;
        BibleStore store(dir.filePath(QStringLiteral("library")));
        const QByteArray bytes = samples::miniBytes();
        QVERIFY(store.installed().isEmpty());
        QVERIFY(store.install(downloaded(bytes, QStringLiteral("etag-1")), QStringLiteral("sum-1")));
        QCOMPARE(store.revision(), quint64(1));
        const auto installed = store.installedVersion(QStringLiteral("mini"));
        QVERIFY(installed);
        QCOMPARE(installed->info.abbreviation, QStringLiteral("BT"));
        QCOMPARE(installed->info.checksum, QStringLiteral("sum-1"));
        QVERIFY(installed->info.partial);
        QCOMPARE(installed->sha256, QString::fromLatin1(samples::sha256Hex(bytes)));
        QCOMPARE(installed->bytes, qint64(bytes.size()));
        QVERIFY(installed->installedAt.isValid());
        QCOMPARE(store.packageBytes(QStringLiteral("mini")), std::optional<QByteArray>(bytes));
        QVERIFY(QFile::exists(dir.filePath(QStringLiteral("library/packages/mini.json"))));
        // Outro store na mesma pasta lê o mesmo.
        QCOMPARE(BibleStore(store.rootDir()).installed(), store.installed());
    }

    void emptyListedChecksumUsesTheEtag()
    {
        QTemporaryDir dir;
        BibleStore store(dir.path());
        QVERIFY(store.install(downloaded(samples::miniBytes(), QStringLiteral("etag-1")), QString()));
        QCOMPARE(store.installedVersion(QStringLiteral("mini"))->info.checksum, QStringLiteral("etag-1"));
    }

    void reinstallReplacesTheVersion()
    {
        QTemporaryDir dir;
        BibleStore store(dir.path());
        QVERIFY(store.install(downloaded(samples::miniBytes()), QStringLiteral("sum-1")));
        QVERIFY(store.install(downloaded(revisedMini()), QStringLiteral("sum-2")));
        QCOMPARE(store.installed().size(), 1);
        QCOMPARE(store.installedVersion(QStringLiteral("mini"))->info.revision, QStringLiteral("2"));
        QCOMPARE(store.packageBytes(QStringLiteral("mini")), std::optional<QByteArray>(revisedMini()));
    }

    void changedFileIsNotTrusted()
    {
        QTemporaryDir dir;
        BibleStore store(dir.path());
        QVERIFY(store.install(downloaded(samples::miniBytes()), QStringLiteral("sum-1")));
        const QString path = store.packagePath(QStringLiteral("mini"));

        // Mesmo tamanho, conteúdo diferente: continua listada, mas o pacote não é lido.
        QByteArray tampered = samples::miniBytes();
        tampered.replace(QByteArrayLiteral("Texto 1]"), QByteArrayLiteral("Texto X]"));
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(tampered), tampered.size());
        file.close();
        QVERIFY(store.installedVersion(QStringLiteral("mini")));
        QVERIFY(!store.packageBytes(QStringLiteral("mini")));
        QVERIFY(!BibleStore::readVerified(path, store.installedVersion(QStringLiteral("mini"))->sha256));

        // Outro tamanho (truncado ou acrescentado): deixa de estar instalada.
        QVERIFY(appendTo(path, QByteArrayLiteral(" ")));
        QVERIFY(!store.installedVersion(QStringLiteral("mini")));
        QVERIFY(store.installed().isEmpty());
        QVERIFY(QFile::remove(path));
        QVERIFY(!store.installedVersion(QStringLiteral("mini")));
    }

    void removesTheVersion()
    {
        QTemporaryDir dir;
        BibleStore store(dir.path());
        QVERIFY(store.install(downloaded(samples::miniBytes()), QStringLiteral("sum-1")));
        const QString path = store.packagePath(QStringLiteral("mini"));
        QVERIFY(store.remove(QStringLiteral("mini")));
        QVERIFY(store.installed().isEmpty());
        QVERIFY(!QFile::exists(path));
        QVERIFY(!store.remove(QStringLiteral("mini")));
        QCOMPARE(store.revision(), quint64(2));
    }

    void catalogPersists()
    {
        QTemporaryDir dir;
        const QList<VersionInfo> catalog{
            {QStringLiteral("mini"), QStringLiteral("Bíblia de Teste"), QStringLiteral("BT"), QStringLiteral("pt-BR"),
                QStringLiteral("1"), true, QStringLiteral("sum-1")},
            {QStringLiteral("outra"), QStringLiteral("Outra"), QStringLiteral("OT"), QStringLiteral("pt-BR"),
                QStringLiteral("3"), false, QStringLiteral("sum-9")},
        };
        {
            BibleStore store(dir.path());
            QVERIFY(store.catalog().isEmpty());
            QVERIFY(store.saveCatalog(catalog));
        }
        QCOMPARE(BibleStore(dir.path()).catalog(), catalog);
    }

    void diskUsage()
    {
        QTemporaryDir dir;
        BibleStore store(dir.filePath(QStringLiteral("library")));
        QCOMPARE(store.diskUsageBytes(), qint64(0));
        QVERIFY(store.install(downloaded(samples::miniBytes()), QStringLiteral("sum-1")));
        QVERIFY(store.diskUsageBytes() > samples::miniBytes().size());
    }

    void failedWriteKeepsThePreviousVersion()
    {
        QTemporaryDir dir;
        BibleStore store(dir.path());
        const QByteArray first = samples::miniBytes();
        QVERIFY(store.install(downloaded(first), QStringLiteral("sum-1")));
        const QString packages = QFileInfo(store.packagePath(QStringLiteral("mini"))).absolutePath();
        const QFileDevice::Permissions original = QFile::permissions(packages);
        QVERIFY(QFile::setPermissions(packages, QFileDevice::ReadOwner | QFileDevice::ExeOwner));
        const bool writable = QFileInfo(packages).isWritable();
        const bool installed = !writable && store.install(downloaded(revisedMini()), QStringLiteral("sum-2"));
        QFile::setPermissions(packages, original);
        if (writable)
            QSKIP("o sistema não respeita a pasta só de leitura (ex.: root)");
        QVERIFY(!installed);
        QCOMPARE(store.installedVersion(QStringLiteral("mini"))->info.checksum, QStringLiteral("sum-1"));
        QCOMPARE(store.packageBytes(QStringLiteral("mini")), std::optional<QByteArray>(first));
    }
};

QTEST_GUILESS_MAIN(StoreTest)
#include "tst_bb_store.moc"
