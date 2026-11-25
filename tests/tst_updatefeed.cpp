#include "UpdateFeed.h"
#include "UpdateFeedSignature.h"
#include "UpdateTestSupport.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QTest>

using namespace fourclip;
using namespace updatetest;

namespace {

const QUrl PackageUrl(QStringLiteral("https://example.org/4clip-test.pkg"));
const QByteArray Package = QByteArrayLiteral("pacote");

QByteArray withChange(const QString &key, const QJsonValue &value)
{
    QJsonObject root = QJsonDocument::fromJson(feedJson(QStringLiteral("0.1.3"), PackageUrl, Package)).object();
    root.insert(key, value);
    return QJsonDocument(root).toJson();
}

QByteArray withPackageChange(const QString &key, const QJsonValue &value)
{
    QJsonObject root = QJsonDocument::fromJson(feedJson(QStringLiteral("0.1.3"), PackageUrl, Package)).object();
    QJsonObject packages = root.value(QStringLiteral("packages")).toObject();
    QJsonObject entry = packages.value(Platform).toObject();
    entry.insert(key, value);
    packages.insert(Platform, entry);
    root.insert(QStringLiteral("packages"), packages);
    return QJsonDocument(root).toJson();
}

} // namespace

// Leitura do 4clip-update.json e conferência da assinatura (Ed25519 sobre os bytes exatos).
class TestUpdateFeed : public QObject
{
    Q_OBJECT

private slots:
    void readsTheReleaseOfThisPlatform()
    {
        const auto result = UpdateFeed::parse(feedJson(QStringLiteral("0.1.3"), PackageUrl, Package), Platform);
        QCOMPARE(result.status, UpdateFeed::Status::Ok);
        QCOMPARE(result.release.version, QVersionNumber(0, 1, 3));
        QCOMPARE(result.release.notes, QStringLiteral("Novidade um\nCorreção dois"));
        QCOMPARE(result.release.package.name, QStringLiteral("4clip-test.pkg"));
        QCOMPARE(result.release.package.size, Package.size());
        QCOMPARE(result.release.package.sha256, QCryptographicHash::hash(Package, QCryptographicHash::Sha256));
        QVERIFY(result.release.publishedAt.isValid());
    }

    void otherPlatformHasNoPackage()
    {
        const auto result = UpdateFeed::parse(feedJson(QStringLiteral("0.1.3"), PackageUrl, Package), QStringLiteral("outro"));
        QCOMPARE(result.status, UpdateFeed::Status::NoPackage);
    }

    void rejectsInvalidFeeds_data()
    {
        QTest::addColumn<QByteArray>("feed");
        QTest::newRow("não é JSON") << QByteArrayLiteral("{");
        QTest::newRow("formato novo") << withChange(QStringLiteral("format"), 2);
        QTest::newRow("canal beta") << withChange(QStringLiteral("channel"), QStringLiteral("beta"));
        QTest::newRow("sem versão") << withChange(QStringLiteral("version"), QString());
        QTest::newRow("notas enormes") << withChange(QStringLiteral("notes"), QString(UpdateFeed::MaxNotesLength + 1, QLatin1Char('a')));
        QTest::newRow("http fora da máquina") << withPackageChange(QStringLiteral("url"), QStringLiteral("http://example.org/a"));
        QTest::newRow("nome com pasta") << withPackageChange(QStringLiteral("name"), QStringLiteral("../4clip.app"));
        QTest::newRow("tamanho zero") << withPackageChange(QStringLiteral("size"), 0);
        QTest::newRow("sha256 curto") << withPackageChange(QStringLiteral("sha256"), QStringLiteral("abcd"));
    }

    void rejectsInvalidFeeds()
    {
        QFETCH(QByteArray, feed);
        QCOMPARE(UpdateFeed::parse(feed, Platform).status, UpdateFeed::Status::Invalid);
    }

    void httpOnlyOnThisComputer()
    {
        QVERIFY(UpdateFeed::isAllowedUrl(QUrl(QStringLiteral("https://github.com/a"))));
        QVERIFY(UpdateFeed::isAllowedUrl(QUrl(QStringLiteral("http://127.0.0.1:8080/a"))));
        QVERIFY(UpdateFeed::isAllowedUrl(QUrl(QStringLiteral("http://localhost/a"))));
        QVERIFY(!UpdateFeed::isAllowedUrl(QUrl(QStringLiteral("http://192.168.0.2/a"))));
        QVERIFY(!UpdateFeed::isAllowedUrl(QUrl(QStringLiteral("file:///tmp/a"))));
    }

    void signatureCoversTheExactBytes()
    {
        const TestKey key;
        const QByteArray feed = feedJson(QStringLiteral("0.1.3"), PackageUrl, Package);
        const QByteArray signature = key.sign(feed);
        using Result = UpdateFeedSignature::Result;
        QCOMPARE(UpdateFeedSignature::verify(feed, signature, key.trusted()), Result::Valid);
        QCOMPARE(UpdateFeedSignature::verify(feed + ' ', signature, key.trusted()), Result::BadSignature);
        QCOMPARE(UpdateFeedSignature::verify(feed, signature, TestKey().trusted()), Result::UnknownKey);
        QCOMPARE(UpdateFeedSignature::verify(feed, QByteArrayLiteral("{}"), key.trusted()), Result::Malformed);
    }

    void keyIdComesFromTheKey()
    {
        const QByteArray zeros(32, '\0');
        // Os 8 primeiros bytes do SHA-256 da chave; a pipeline (release.yml) calcula igual.
        QCOMPARE(UpdateFeedSignature::keyIdFor(zeros), QStringLiteral("66687aadf862bd77"));
        QVERIFY(UpdateFeedSignature::trustedKeysFrom({QByteArrayLiteral("não é base64!")}).isEmpty());
    }

    void embeddedKeysAreValid()
    {
        const QList<QByteArray> keys = embeddedUpdateKeys();
        QCOMPARE(UpdateFeedSignature::trustedKeysFrom(keys).keyIds().size(), keys.size());
    }
};

QTEST_GUILESS_MAIN(TestUpdateFeed)
#include "tst_updatefeed.moc"
