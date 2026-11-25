#include "ApiTestRig.h"

#include <QJsonArray>
#include <QTest>

using namespace fourclip;
using fourclip::test::ApiTestRig;

// Parear app mobile: código de 6 dígitos, 5 minutos, uso único, limite de tentativas (relógio do
// teste), e o pair pelo WebSocket. Pela HTTP não há pareamento.
class TestApiPairing : public QObject
{
    Q_OBJECT

private:
    ApiTestRig *rig = nullptr;

private slots:
    void init() { rig = new ApiTestRig; QVERIFY(rig->webSocket->isListening() && rig->http->isListening()); }
    void cleanup() { delete rig; }

    void pairingCodeHasSixDigitsAndExpiresInFiveMinutes()
    {
        QVERIFY(!rig->pairing->active());
        QVERIFY(rig->pairing->code().isEmpty());
        QSignalSpy changed(rig->pairing, &ApiPairing::codeChanged);
        rig->pairing->generate();
        QCOMPARE(changed.size(), 1);
        QVERIFY(rig->pairing->active());
        QCOMPARE(rig->pairing->digits().size(), ApiPairing::CodeDigits);
        QCOMPARE(rig->pairing->code(), rig->pairing->digits().left(3) + QLatin1Char(' ') + rig->pairing->digits().mid(3));
        QCOMPARE(rig->pairing->secondsLeft(), 300);
        rig->now = rig->now.addSecs(299);
        QCOMPARE(rig->pairing->secondsLeft(), 1);
        rig->now = rig->now.addSecs(1);
        QVERIFY(!rig->pairing->active());
        QVERIFY(rig->pairing->expired());
        QVERIFY(rig->pairing->code().isEmpty());
    }

    void rightCodeCreatesAMobileTokenOnce()
    {
        rig->pairing->generate();
        const QString code = rig->pairing->code(); // com o espaço, como o operador lê
        const ApiPairing::Result result = rig->pairing->pair(code, QStringLiteral("iPhone de Ana"));
        QCOMPARE(result.outcome, ApiPairing::Outcome::Paired);
        QCOMPARE(result.permissions, mobileAppPermissions());
        const std::optional<ApiGrant> grant = rig->tokens->authenticate(result.token);
        QVERIFY(grant);
        QCOMPARE(grant->tokenName, QStringLiteral("iPhone de Ana"));
        QCOMPARE(rig->tokens->permissions(grant->tokenId), mobileAppPermissions());
        QCOMPARE(rig->pairing->pairedName(), QStringLiteral("iPhone de Ana"));
        QVERIFY(!rig->pairing->active());
        QVERIFY(!rig->pairing->expired());

        QCOMPARE(rig->pairing->pair(code, QStringLiteral("Outro")).outcome, ApiPairing::Outcome::InvalidCode); // uso único
        QCOMPARE(rig->tokens->tokens().size(), 1);
    }

    void pairingWithoutClientNameUsesAppMobile()
    {
        rig->pairing->generate();
        QCOMPARE(rig->pairing->pair(rig->pairing->digits(), QString()).outcome, ApiPairing::Outcome::Paired);
        QCOMPARE(rig->tokens->tokens().first().name, QStringLiteral("App mobile"));
    }

    void wrongOrExpiredCodeIsRefused()
    {
        QCOMPARE(rig->pairing->pair(QStringLiteral("123456"), {}).outcome, ApiPairing::Outcome::InvalidCode); // sem código
        rig->pairing->generate();
        const QString digits = rig->pairing->digits();
        const QString wrong = digits == QStringLiteral("000000") ? QStringLiteral("000001") : QStringLiteral("000000");
        QCOMPARE(rig->pairing->pair(wrong, {}).outcome, ApiPairing::Outcome::InvalidCode);
        rig->now = rig->now.addSecs(ApiPairing::ValiditySeconds);
        QCOMPARE(rig->pairing->pair(digits, {}).outcome, ApiPairing::Outcome::Expired);
        QVERIFY(rig->tokens->tokens().isEmpty());
    }

    // Quem tenta adivinhar: depois de 5 erros no último minuto, nem o código certo passa.
    void tooManyFailuresLockPairingForAMinute()
    {
        rig->pairing->generate();
        const QString digits = rig->pairing->digits();
        const QString wrong = digits == QStringLiteral("000000") ? QStringLiteral("000001") : QStringLiteral("000000");
        for (int i = 0; i < ApiPairing::MaxFailuresPerWindow; ++i)
            QCOMPARE(rig->pairing->pair(wrong, {}).outcome, ApiPairing::Outcome::InvalidCode);
        QCOMPARE(rig->pairing->pair(digits, {}).outcome, ApiPairing::Outcome::TooManyAttempts);
        rig->now = rig->now.addSecs(ApiPairing::FailureWindowSeconds - 1);
        QCOMPARE(rig->pairing->pair(digits, {}).outcome, ApiPairing::Outcome::TooManyAttempts);
        rig->now = rig->now.addSecs(1);
        QCOMPARE(rig->pairing->pair(digits, {}).outcome, ApiPairing::Outcome::Paired);
    }

    // Bug: a contagem parava ~1 s antes de vencer (secsTo trunca) e a tela ficava presa no
    // código, com "Expira em 0:00", sem nunca mostrar que venceu.
    void countdownStopsOnlyWhenTheCodeExpires()
    {
        rig->pairing->generate();
        QList<bool> activeOnChange;
        connect(rig->pairing, &ApiPairing::codeChanged, rig->pairing,
                [this, &activeOnChange] { activeOnChange.append(rig->pairing->active()); });
        const QDateTime start = rig->now;
        rig->now = start.addMSecs(qint64(ApiPairing::ValiditySeconds) * 1000 - 500);
        QCOMPARE(rig->pairing->secondsLeft(), 1);
        rig->pairing->tick();
        QVERIFY(activeOnChange.isEmpty());
        rig->now = start.addSecs(ApiPairing::ValiditySeconds);
        rig->pairing->tick();
        QCOMPARE(activeOnChange, QList<bool>{false});
        QVERIFY(rig->pairing->expired());
        QCOMPARE(rig->pairing->secondsLeft(), 0);
    }

    // Quem enche a janela de erros não trava o código novo que o operador gera.
    void newCodeClearsTheFailureWindow()
    {
        rig->pairing->generate();
        for (int i = 0; i < ApiPairing::MaxFailuresPerWindow; ++i)
            rig->pairing->pair(rig->wrongCode(), {});
        QCOMPARE(rig->pairing->pair(rig->pairing->digits(), {}).outcome, ApiPairing::Outcome::TooManyAttempts);
        rig->pairing->generate();
        QCOMPARE(rig->pairing->pair(rig->pairing->digits(), {}).outcome, ApiPairing::Outcome::Paired);
    }

    // Sem código não há o que adivinhar: errar não enche a janela.
    void attemptsWithoutACodeDoNotCount()
    {
        for (int i = 0; i <= ApiPairing::MaxFailuresPerWindow; ++i)
            QCOMPARE(rig->pairing->pair(QStringLiteral("000000"), {}).outcome, ApiPairing::Outcome::InvalidCode);
    }

    void pairingModelIsReadInputsAndAudio()
    {
        QCOMPARE(ApiPairing::permissionKeys(),
                 (QStringList{QStringLiteral("read"), QStringLiteral("inputs"), QStringLiteral("audio")}));
    }

    void newCodeReplacesTheOldOne()
    {
        rig->pairing->generate();
        const QString first = rig->pairing->digits();
        do {
            rig->pairing->generate();
        } while (rig->pairing->digits() == first);
        QCOMPARE(rig->pairing->pair(first, {}).outcome, ApiPairing::Outcome::InvalidCode);
    }

    void pairThenHelloOnTheSameConnection()
    {
        rig->pairing->generate();
        QWebSocket *client = rig->connectClient();
        const QJsonObject paired = rig->exchange(client, rig->pairMessage(rig->pairing->code()));
        QCOMPARE(paired.value(QStringLiteral("type")).toString(), QStringLiteral("paired"));
        QCOMPARE(paired.value(QStringLiteral("id")).toString(), QStringLiteral("p"));
        const QString secret = paired.value(QStringLiteral("token")).toString();
        QVERIFY(secret.startsWith(QStringLiteral("stk_")));
        QCOMPARE(paired.value(QStringLiteral("permissions")).toArray().size(), 3);
        QVERIFY(rig->webSocket->clients().isEmpty()); // ainda falta o hello

        const QJsonObject reply = rig->exchange(client, rig->hello(secret, QStringLiteral("4clip Remoto")));
        QVERIFY(reply.value(QStringLiteral("ok")).toBool());
        QCOMPARE(rig->webSocket->clients().first().tokenName, QStringLiteral("iPhone de Ana"));
        QVERIFY(!rig->pairing->active()); // uso único
    }

    void wrongPairCodeAnswersAndTooManyClose()
    {
        rig->pairing->generate();
        QWebSocket *client = rig->connectClient();
        const QJsonObject first = rig->exchange(client, rig->pairMessage(rig->wrongCode()));
        QCOMPARE(first.value(QStringLiteral("type")).toString(), QStringLiteral("error"));
        QCOMPARE(first.value(QStringLiteral("code")).toString(), QStringLiteral("invalid_code"));
        QVERIFY(client->isValid());
        rig->exchange(client, rig->pairMessage(rig->wrongCode()));
        QCOMPARE(rig->closeCodeAfter(client, rig->pairMessage(rig->wrongCode())), ApiProtocol::CloseUnauthorized);
        QVERIFY(rig->tokens->tokens().isEmpty());
    }

    void expiredPairCodeIsRefused()
    {
        rig->pairing->generate();
        const QString code = rig->pairing->digits();
        rig->now = rig->now.addSecs(ApiPairing::ValiditySeconds + 1);
        QWebSocket *client = rig->connectClient();
        QCOMPARE(rig->exchange(client, rig->pairMessage(code)).value(QStringLiteral("code")).toString(), QStringLiteral("code_expired"));
        QVERIFY(rig->tokens->tokens().isEmpty());
    }

    // O limite vale para todas as conexões juntas: trocar de conexão não dá mais chances.
    void pairingLockIsGlobal()
    {
        rig->pairing->generate();
        for (int i = 0; i < ApiPairing::MaxFailuresPerWindow; ++i) {
            QWebSocket *client = rig->connectClient();
            rig->exchange(client, rig->pairMessage(rig->wrongCode()));
        }
        QWebSocket *client = rig->connectClient();
        QCOMPARE(rig->exchange(client, rig->pairMessage(rig->pairing->digits())).value(QStringLiteral("code")).toString(),
                 QStringLiteral("too_many_attempts"));
        QVERIFY(rig->tokens->tokens().isEmpty());
    }

    void httpHasNoPairing()
    {
        rig->pairing->generate();
        QCOMPARE(rig->status(rig->get(QStringLiteral("/api/v1/pair?code=%1").arg(rig->pairing->digits()))), 404);
        QVERIFY(rig->pairing->active());
    }
};

QTEST_MAIN(TestApiPairing)
#include "tst_apipairing.moc"
