#include "PluginChannel.h"
#include "PluginToken.h"

#include <QLocalSocket>
#include <QPointer>
#include <QSignalSpy>
#include <QtTest>

using fourclip::PluginChannel;

class TestChannel : public QObject
{
    Q_OBJECT

private:
    static constexpr int ShortTimeoutMs = 200;
    static constexpr int WaitMs = 5000;

    static void connectClient(QLocalSocket &client, const PluginChannel &channel)
    {
        client.connectToServer(channel.serverName());
        QVERIFY(client.waitForConnected(WaitMs));
    }

private slots:
    void tokenIsRandomHex()
    {
        const QByteArray first = fourclip::PluginToken::generate();
        QCOMPARE(first.size(), 64);
        QVERIFY(!QByteArray::fromHex(first).isEmpty());
        QVERIFY(first != fourclip::PluginToken::generate());
        QVERIFY(fourclip::PluginToken::matches(first, first));
        QVERIFY(!fourclip::PluginToken::matches(first, first.left(63)));
        QVERIFY(!fourclip::PluginToken::matches(QByteArray(), QByteArray()));
    }

    void rightTokenHandsOverSocket()
    {
        PluginChannel channel(WaitMs);
        QVERIFY(channel.listen());
        QPointer<QLocalSocket> socket;
        connect(&channel, &PluginChannel::authenticated, this,
                [&socket](QLocalSocket *received) { socket = received; });
        QLocalSocket client;
        connectClient(client, channel);
        client.write(channel.token() + '\n');
        QTRY_VERIFY_WITH_TIMEOUT(socket, WaitMs);
        QCOMPARE(socket->state(), QLocalSocket::ConnectedState);
    }

    void wrongTokenIsRefused()
    {
        PluginChannel channel(WaitMs);
        QVERIFY(channel.listen());
        bool authenticated = false;
        connect(&channel, &PluginChannel::authenticated, this, [&authenticated] { authenticated = true; });
        QSignalSpy rejected(&channel, &PluginChannel::rejected);
        QLocalSocket client;
        connectClient(client, channel);
        QByteArray wrong = channel.token();
        wrong[0] = wrong.at(0) == 'a' ? 'b' : 'a';
        client.write(wrong + '\n');
        QTRY_COMPARE_WITH_TIMEOUT(rejected.size(), 1, WaitMs);
        QTRY_COMPARE_WITH_TIMEOUT(client.state(), QLocalSocket::UnconnectedState, WaitMs);
        QVERIFY(!authenticated);
    }

    void longLineIsRefused()
    {
        PluginChannel channel(WaitMs);
        QVERIFY(channel.listen());
        QSignalSpy rejected(&channel, &PluginChannel::rejected);
        QLocalSocket client;
        connectClient(client, channel);
        client.write(QByteArray(1000, 'a'));
        QTRY_COMPARE_WITH_TIMEOUT(rejected.size(), 1, WaitMs);
    }

    void silenceTimesOut()
    {
        PluginChannel channel(ShortTimeoutMs);
        QVERIFY(channel.listen());
        QSignalSpy rejected(&channel, &PluginChannel::rejected);
        QLocalSocket client;
        connectClient(client, channel);
        QTRY_COMPARE_WITH_TIMEOUT(rejected.size(), 1, WaitMs);
    }

    // Um aperto de mão por vez: quem chega enquanto outro não mandou o token é desligado, e o
    // primeiro continua valendo.
    void extraConnectionWhileWaitingIsDropped()
    {
        PluginChannel channel(WaitMs);
        QVERIFY(channel.listen());
        QPointer<QLocalSocket> socket;
        connect(&channel, &PluginChannel::authenticated, this,
                [&socket](QLocalSocket *received) { socket = received; });
        QLocalSocket first;
        connectClient(first, channel);
        QTest::qWait(50);
        QLocalSocket second;
        second.connectToServer(channel.serverName());
        QTRY_COMPARE_WITH_TIMEOUT(second.state(), QLocalSocket::UnconnectedState, WaitMs);
        first.write(channel.token() + '\n');
        QTRY_VERIFY_WITH_TIMEOUT(socket, WaitMs);
    }

    // "<token> controllers": a segunda conexão, a dos controladores do QML do pacote. Com os
    // dois papéis atendidos o servidor fecha.
    void controllersConnectionIsTheSecondRole()
    {
        PluginChannel channel(WaitMs);
        QVERIFY(channel.listen());
        QSignalSpy bridge(&channel, &PluginChannel::authenticated);
        QSignalSpy controllers(&channel, &PluginChannel::controllersConnected);
        QLocalSocket main;
        connectClient(main, channel);
        main.write(channel.token() + '\n');
        QTRY_COMPARE_WITH_TIMEOUT(bridge.size(), 1, WaitMs);
        QLocalSocket second;
        connectClient(second, channel);
        second.write(channel.token() + " controllers\n");
        QTRY_COMPARE_WITH_TIMEOUT(controllers.size(), 1, WaitMs);
        QCOMPARE(bridge.size(), 1);
        QLocalSocket third;
        third.connectToServer(channel.serverName());
        QVERIFY(!third.waitForConnected(ShortTimeoutMs));
    }

    // Depois da ponte, papel repetido só desliga aquela conexão: o plugin continua.
    void repeatedRoleIsDropped()
    {
        PluginChannel channel(WaitMs);
        QVERIFY(channel.listen());
        QSignalSpy bridge(&channel, &PluginChannel::authenticated);
        QSignalSpy rejected(&channel, &PluginChannel::rejected);
        QLocalSocket main;
        connectClient(main, channel);
        main.write(channel.token() + '\n');
        QTRY_COMPARE_WITH_TIMEOUT(bridge.size(), 1, WaitMs);
        QLocalSocket again;
        connectClient(again, channel);
        again.write(channel.token() + '\n');
        QTRY_COMPARE_WITH_TIMEOUT(again.state(), QLocalSocket::UnconnectedState, WaitMs);
        QCOMPARE(bridge.size(), 1);
        QCOMPARE(rejected.size(), 0);
    }

    // Conexão com token errado depois da ponte autenticada (sem controlador, o servidor continua
    // aberto): desligada sem derrubar o plugin, e o controlador ainda pode chegar.
    void wrongTokenAfterTheBridgeKeepsThePlugin()
    {
        PluginChannel channel(ShortTimeoutMs);
        QVERIFY(channel.listen());
        QSignalSpy bridge(&channel, &PluginChannel::authenticated);
        QSignalSpy controllers(&channel, &PluginChannel::controllersConnected);
        QSignalSpy rejected(&channel, &PluginChannel::rejected);
        QLocalSocket main;
        connectClient(main, channel);
        main.write(channel.token() + '\n');
        QTRY_COMPARE_WITH_TIMEOUT(bridge.size(), 1, WaitMs);

        QLocalSocket stranger;
        connectClient(stranger, channel);
        stranger.write("errado\n");
        QTRY_COMPARE_WITH_TIMEOUT(stranger.state(), QLocalSocket::UnconnectedState, WaitMs);
        QLocalSocket silent;
        connectClient(silent, channel);
        QTRY_COMPARE_WITH_TIMEOUT(silent.state(), QLocalSocket::UnconnectedState, WaitMs); // prazo
        QCOMPARE(rejected.size(), 0);
        QCOMPARE(main.state(), QLocalSocket::ConnectedState);

        QLocalSocket second;
        connectClient(second, channel);
        second.write(channel.token() + " controllers\n");
        QTRY_COMPARE_WITH_TIMEOUT(controllers.size(), 1, WaitMs);
        QCOMPARE(rejected.size(), 0);
    }

    void unknownRoleIsRefused()
    {
        PluginChannel channel(WaitMs);
        QVERIFY(channel.listen());
        QSignalSpy controllers(&channel, &PluginChannel::controllersConnected);
        QSignalSpy rejected(&channel, &PluginChannel::rejected);
        QLocalSocket client;
        connectClient(client, channel);
        client.write(channel.token() + " janelas\n");
        QTRY_COMPARE_WITH_TIMEOUT(rejected.size(), 1, WaitMs);
        QCOMPARE(controllers.size(), 0);
    }
};

QTEST_GUILESS_MAIN(TestChannel)
#include "tst_ext_channel.moc"
