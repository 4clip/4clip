#include "HubFixture.h"

#include "PlacarActions.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTest>
#include <QWebSocket>

using namespace fourclip;
using namespace fourclip::placar;
using namespace fourclip::placar::test;

namespace {

QJsonObject parse(const QVariant &message)
{
    return QJsonDocument::fromJson(message.toString().toUtf8()).object();
}

int statusOf(QNetworkAccessManager &network, const QUrl &url, QByteArray *body = nullptr)
{
    std::unique_ptr<QNetworkReply> reply(network.get(QNetworkRequest(url)));
    if (!QTest::qWaitFor([&] { return reply->isFinished(); }, 5000))
        return -1;
    if (body)
        *body = reply->readAll();
    return reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
}

} // namespace

// A scoreboard.html pela fonte web local: o PanelServer comum com o prefixo /sb/ e a página do
// Placar, só em 127.0.0.1, token errado dá 404, e o estado chega pelo WebSocket com `revision`
// crescente (conexão nova recebe o estado atual na hora).
class PageServerTest : public QObject
{
    Q_OBJECT

private:
    static QUrl pageOf(HubFixture &f)
    {
        f.host.webPagesShown = true;
        f.addInput(1, draftState());
        return f.host.pages.value(1).url;
    }

private slots:
    void servesTheScoreboardPageOnLocalhost()
    {
        HubFixture f;
        const QUrl url = pageOf(f);
        QCOMPARE(url.scheme(), QStringLiteral("http"));
        QCOMPARE(url.host(), QStringLiteral("127.0.0.1"));
        QVERIFY(url.port() > 0);
        QNetworkAccessManager network;
        QByteArray body;
        QCOMPARE(statusOf(network, url, &body), 200);
        QVERIFY(body.contains("id=\"bar\""));
        QVERIFY(body.contains("id=\"full\""));
    }

    void wrongTokenOrPrefixIsNotFound()
    {
        HubFixture f;
        const QUrl url = pageOf(f);
        QNetworkAccessManager network;
        QUrl wrong = url;
        wrong.setPath(QStringLiteral("/sb/token-que-nao-existe"));
        QCOMPARE(statusOf(network, wrong), 404);
        QUrl panel = url; // o prefixo do Meu Hinário não serve o placar
        panel.setPath(url.path().replace(QStringLiteral("/sb/"), QStringLiteral("/panel/")));
        QCOMPARE(statusOf(network, panel), 404);
    }

    void stateArrivesByWebSocketWithGrowingRevision()
    {
        HubFixture f;
        QUrl url = pageOf(f);
        url.setScheme(QStringLiteral("ws"));
        url.setPath(url.path() + QStringLiteral("/ws"));
        QWebSocket socket;
        QSignalSpy messages(&socket, &QWebSocket::textMessageReceived);
        socket.open(url);
        QTRY_COMPARE(messages.size(), 1); // conexão nova recebe o estado atual
        const QJsonObject first = parse(messages.at(0).at(0));
        QCOMPARE(first.value(QStringLiteral("type")).toString(), QStringLiteral("state"));
        QCOMPARE(first.value(QStringLiteral("layout")).toString(), QStringLiteral("bar"));
        QCOMPARE(first.value(QStringLiteral("home")).toObject().value(QStringLiteral("short")).toString(),
                 QStringLiteral("SED"));

        QVERIFY(f.run(Actions::HomePlus));
        QTRY_COMPARE(messages.size(), 2);
        const QJsonObject second = parse(messages.at(1).at(0));
        QVERIFY(second.value(QStringLiteral("revision")).toInt() > first.value(QStringLiteral("revision")).toInt());
        QCOMPARE(second.value(QStringLiteral("home")).toObject().value(QStringLiteral("points")).toInt(), 1);
        QCOMPARE(second.value(QStringLiteral("session")), first.value(QStringLiteral("session")));
    }

    void tickSendsNothingToThePage()
    {
        HubFixture f;
        QUrl url = pageOf(f);
        QVERIFY(f.run(Actions::ClockToggle));
        url.setScheme(QStringLiteral("ws"));
        url.setPath(url.path() + QStringLiteral("/ws"));
        QWebSocket socket;
        QSignalSpy messages(&socket, &QWebSocket::textMessageReceived);
        socket.open(url);
        QTRY_COMPARE(messages.size(), 1);
        QVERIFY(parse(messages.at(0).at(0)).value(QStringLiteral("clock")).toObject().value(QStringLiteral("running")).toBool());
        f.now += 3000;
        f.hub->tick();
        QTest::qWait(100);
        QCOMPARE(messages.size(), 1); // o relógio corre dentro da página
    }

    // A página recarregada (ou que reconecta) recebe o último estado de novo: com `clock.at` ela
    // soma o que passou desde a medida. Antes contava do instante da chegada e ficava atrasada.
    void reconnectedPageCanRebuildTheRunningClock()
    {
        HubFixture f;
        QUrl url = pageOf(f);
        QVERIFY(f.run(Actions::ClockToggle));
        constexpr qint64 Later = 20 * 60 * 1000; // 20 minutos depois, sem commit no meio
        f.now += Later;
        f.wall += Later;
        f.hub->tick();
        url.setScheme(QStringLiteral("ws"));
        url.setPath(url.path() + QStringLiteral("/ws"));
        QWebSocket socket;
        QSignalSpy messages(&socket, &QWebSocket::textMessageReceived);
        socket.open(url);
        QTRY_COMPARE(messages.size(), 1);
        const QJsonObject clock = parse(messages.at(0).at(0)).value(QStringLiteral("clock")).toObject();
        QVERIFY(clock.value(QStringLiteral("running")).toBool());
        const qint64 measuredAt = clock.value(QStringLiteral("at")).toInteger();
        QVERIFY(measuredAt > 0);
        const qint64 rebuilt = clock.value(QStringLiteral("ms")).toInteger() + (f.wall - measuredAt);
        QCOMPARE(rebuilt, f.hub->match().clockDisplayMs(f.now));
    }
};

QTEST_MAIN(PageServerTest)
#include "tst_sb_pageserver.moc"
