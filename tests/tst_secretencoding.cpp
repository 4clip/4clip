#include "SecretEncoding.h"

#include <QTest>

using namespace fourclip;

// Regras comuns aos cofres do Windows e do Linux. O cofre real só se confere no próprio sistema.
class TestSecretEncoding : public QObject
{
    Q_OBJECT

private slots:
    void targetNameJoinsServiceAndKey()
    {
        QCOMPARE(SecretEncoding::targetName(QStringLiteral("4clip"), QStringLiteral("api/token")),
                 QStringLiteral("4clip/api/token"));
    }

    void targetNameKeepsKeysApart()
    {
        QVERIFY(SecretEncoding::targetName(QStringLiteral("4clip"), QStringLiteral("webhooks/1/secret"))
                != SecretEncoding::targetName(QStringLiteral("4clip"), QStringLiteral("webhooks/1/header/0")));
    }

    void labelShowsServiceAndKey()
    {
        QCOMPARE(SecretEncoding::label(QStringLiteral("4clip"), QStringLiteral("cloud/s3/secret")),
                 QStringLiteral("4clip: cloud/s3/secret"));
    }

    void encodeAndDecodeKeepUtf8()
    {
        const QString value = QStringLiteral("chave-ção-✓");
        const std::optional<QByteArray> bytes = SecretEncoding::encode(value, 64);
        QVERIFY(bytes.has_value());
        QCOMPARE(*bytes, value.toUtf8());
        QCOMPARE(SecretEncoding::decode(bytes->constData(), bytes->size()), value);
    }

    void encodeRefusesWhatPassesTheLimit()
    {
        const QString value(11, QLatin1Char('a'));
        QVERIFY(SecretEncoding::encode(value, 11).has_value());
        QVERIFY(!SecretEncoding::encode(value, 10).has_value());
    }

    // "ç" ocupa 2 bytes: o limite é em bytes, não em letras.
    void encodeCountsBytesNotLetters()
    {
        QVERIFY(!SecretEncoding::encode(QStringLiteral("çç"), 3).has_value());
    }

    void decodeOfNothingIsEmpty()
    {
        QVERIFY(SecretEncoding::decode(nullptr, 4).isEmpty());
        QVERIFY(SecretEncoding::decode("abc", 0).isEmpty());
    }
};

QTEST_MAIN(TestSecretEncoding)
#include "tst_secretencoding.moc"
