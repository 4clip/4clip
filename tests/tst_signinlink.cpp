#include "SignInLink.h"

#include <QtTest>
#include <QUrl>

using namespace fourclip;

// Link fourclip://signin?code=… do botão "Abrir o 4clip" da conta: o que vem de fora e o que passa.
class TestSignInLink : public QObject
{
    Q_OBJECT

    static QString hexCode(int length = 64) { return QString(length, QLatin1Char('a')); }

private slots:
    void readsTheCodeOfAWellFormedLink()
    {
        const SignInLink link = SignInLink::parse(QUrl(QStringLiteral("fourclip://signin?code=%1").arg(hexCode())));
        QVERIFY(link.recognized);
        QCOMPARE(link.code, hexCode());

        const SignInLink upper = SignInLink::parse(QUrl(QStringLiteral("FOURCLIP://SignIn?code=%1").arg(QStringLiteral("AB").repeated(32))));
        QVERIFY(upper.recognized);
        QCOMPARE(upper.code, QStringLiteral("ab").repeated(32));
    }

    void ignoresOtherSchemesAndCommands()
    {
        QVERIFY(!SignInLink::parse(QUrl(QStringLiteral("https://signin?code=%1").arg(hexCode()))).recognized);
        QVERIFY(!SignInLink::parse(QUrl(QStringLiteral("fourclip://open?preset=Culto"))).recognized);
        QVERIFY(!SignInLink::parse(QUrl()).recognized);
    }

    void dropsCodesWithTheWrongShape()
    {
        const QStringList codes{{}, hexCode(SignInLink::MinCodeLength - 1), hexCode(SignInLink::MaxCodeLength + 1),
                                QStringLiteral("zz").repeated(32), QStringLiteral("%00").repeated(32)};
        for (const QString &code : codes) {
            const SignInLink link = SignInLink::parse(QUrl(QStringLiteral("fourclip://signin?code=") + code));
            QVERIFY(link.recognized);
            QVERIFY2(link.code.isEmpty(), qPrintable(code));
        }
        QVERIFY(SignInLink::parse(QUrl(QStringLiteral("fourclip://signin"))).code.isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestSignInLink)
#include "tst_signinlink.moc"
