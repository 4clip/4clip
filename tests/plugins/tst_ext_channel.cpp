#include "PluginChannel.h"
#include "PluginToken.h"

#include <QLocalSocket>
#include <QPointer>
#include <QSignalSpy>
#include <QtTest>

using take::PluginChannel;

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
        const QByteArray first = take::PluginToken::generate();
        QCOMPARE(first.size(), 64);
        QVERIFY(!QByteArray::fromHex(first).isEmpty());
        QVERIFY(first != take::PluginToken::generate());
        QVERIFY(take::PluginToken::matches(first, first));
        QVERIFY(!take::PluginToken::matches(first, first.left(63)));
        QVERIFY(!take::PluginToken::matches(QByteArray(), QByteArray()));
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

    void acceptsOnlyOneConnection()
    {
        PluginChannel channel(WaitMs);
        QVERIFY(channel.listen());
        QLocalSocket first;
        connectClient(first, channel);
        QTest::qWait(50); // o servidor atende a primeira e fecha
        QLocalSocket second;
        second.connectToServer(channel.serverName());
        QVERIFY(!second.waitForConnected(ShortTimeoutMs));
    }
};

QTEST_GUILESS_MAIN(TestChannel)
#include "tst_ext_channel.moc"
