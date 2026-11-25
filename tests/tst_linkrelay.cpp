#include "LinkRelay.h"
#include "UrlSchemeRegistration.h"

#include <QDeadlineTimer>
#include <QLocalSocket>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QUuid>

#include <chrono>
#include <functional>
#include <future>

using namespace fourclip;

// Link fourclip:// de um segundo processo para o 4clip aberto (Windows, Linux), e o registro do
// esquema no Windows.
class TestLinkRelay : public QObject
{
    Q_OBJECT

private:
    QString name;

    static constexpr int WaitMs = 2000;
    static constexpr int PollMs = 10;

    // Manda de outra thread, como faria o outro processo, com o laço de eventos desta rodando:
    // no Windows o pipe do QLocalServer não tem buffer, e a escrita só termina quando o servidor
    // (nesta thread) lê. Mandando daqui mesmo, as duas pontas se esperariam até o prazo.
    static bool fromAnotherThread(const std::function<bool()> &send)
    {
        std::future<bool> sent = std::async(std::launch::async, send);
        QDeadlineTimer deadline(WaitMs * 2);
        while (sent.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready && !deadline.hasExpired())
            QTest::qWait(PollMs);
        return sent.get();
    }

    bool send(const QUrl &link) const
    {
        return fromAnotherThread([name = name, link] { return LinkRelay::send(name, link); });
    }

    // Bytes quaisquer no canal. Não confere se a escrita terminou: o relay pode derrubar a
    // conexão no meio (mensagem grande demais), e o que importa é o que ele faz com elas.
    void sendRaw(const QByteArray &bytes) const
    {
        fromAnotherThread([name = name, bytes] {
            QLocalSocket socket;
            socket.connectToServer(name, QIODevice::ReadWrite); // como LinkRelay::send
            if (!socket.waitForConnected(WaitMs))
                return false;
            socket.write(bytes);
            const bool written = socket.bytesToWrite() == 0 || socket.waitForBytesWritten(WaitMs);
            socket.disconnectFromServer();
            return written;
        });
    }

private slots:
    void init() { name = QStringLiteral("fourclip-test-") + QUuid::createUuid().toString(QUuid::Id128).left(12); }

    void findsTheLinkAmongTheArguments()
    {
        const QUrl link(QStringLiteral("fourclip://open?preset=Culto%20de%20domingo"));
        QCOMPARE(LinkRelay::linkIn({QStringLiteral("4clip"), link.toString(QUrl::FullyEncoded)}), link);
        QCOMPARE(LinkRelay::linkIn({QStringLiteral("4clip"), QStringLiteral("--open=main"), QStringLiteral("FOURCLIP://open")}),
                 QUrl(QStringLiteral("FOURCLIP://open")));
        // O nome do programa, opções, arquivos e outros esquemas não são links do 4clip.
        QVERIFY(!LinkRelay::linkIn({QStringLiteral("fourclip://open")}).isValid());
        QVERIFY(!LinkRelay::linkIn({QStringLiteral("4clip"), QStringLiteral("--open=presets")}).isValid());
        QVERIFY(!LinkRelay::linkIn({QStringLiteral("4clip"), QStringLiteral("https://fourclip.app/open")}).isValid());
        QVERIFY(!LinkRelay::linkIn({QStringLiteral("4clip"), QStringLiteral("/tmp/domingo.4clip")}).isValid());
        const QString huge = QStringLiteral("fourclip://open?preset=") + QString(LinkRelay::MaxMessageBytes, QLatin1Char('a'));
        QVERIFY(!LinkRelay::linkIn({QStringLiteral("4clip"), huge}).isValid());
    }

    void openFourclipReceivesTheLinkFromAnotherProcess()
    {
        LinkRelay relay(name);
        QVERIFY(relay.listen());
        QSignalSpy received(&relay, &LinkRelay::received);
        const QUrl link(QStringLiteral("fourclip://open?preset=Ora%C3%A7%C3%A3o%20de%20quarta"));

        QVERIFY(send(link));

        QVERIFY(received.count() == 1 || received.wait(WaitMs));
        QCOMPARE(received.first().first().toUrl(), link);
    }

    void nobodyListeningMeansThisProcessOpensTheLink()
    {
        QVERIFY(!LinkRelay::send(name, QUrl(QStringLiteral("fourclip://open?preset=x"))));
    }

    void onlyFourclipLinksAreSent()
    {
        LinkRelay relay(name);
        QVERIFY(relay.listen());
        QVERIFY(!LinkRelay::send(name, QUrl()));
        QVERIFY(!LinkRelay::send(name, QUrl(QStringLiteral("https://fourclip.app/open?preset=x"))));
        QVERIFY(!LinkRelay::send(name, QUrl::fromLocalFile(QStringLiteral("/tmp/domingo.4clip"))));
    }

    void whatIsNotALinkIsIgnored_data()
    {
        QTest::addColumn<QByteArray>("bytes");
        QTest::newRow("outro esquema") << QByteArray("file:///etc/passwd\n");
        QTest::newRow("texto qualquer") << QByteArray("abrir tudo\n");
        QTest::newRow("linha vazia") << QByteArray("\n");
        QTest::newRow("sem fim de linha") << QByteArray("fourclip://open?preset=x");
        QTest::newRow("grande demais") << QByteArray("fourclip://open?preset=") + QByteArray(LinkRelay::MaxMessageBytes * 2, 'a');
    }

    void whatIsNotALinkIsIgnored()
    {
        QFETCH(QByteArray, bytes);
        LinkRelay relay(name);
        QVERIFY(relay.listen());
        QSignalSpy received(&relay, &LinkRelay::received);

        sendRaw(bytes);
        // Um link bom logo depois: o primeiro pedido não chegou e o canal continua de pé.
        QVERIFY(send(QUrl(QStringLiteral("fourclip://open?preset=depois"))));

        QVERIFY(received.count() == 1 || received.wait(WaitMs));
        QCOMPARE(received.count(), 1);
        QCOMPARE(received.first().first().toUrl(), QUrl(QStringLiteral("fourclip://open?preset=depois")));
    }

    void secondFourclipLeavesTheChannelToTheFirst()
    {
        LinkRelay first(name);
        LinkRelay second(name);
        QVERIFY(first.listen());
        QVERIFY(!second.listen());
        QSignalSpy toFirst(&first, &LinkRelay::received);
        QSignalSpy toSecond(&second, &LinkRelay::received);

        QVERIFY(send(QUrl(QStringLiteral("fourclip://open"))));

        QVERIFY(toFirst.count() == 1 || toFirst.wait(WaitMs));
        QCOMPARE(toSecond.count(), 0);
    }

    void channelIsFreeAgainAfterTheFourclipCloses()
    {
        {
            LinkRelay closed(name);
            QVERIFY(closed.listen());
        }
        LinkRelay relay(name);
        QVERIFY(relay.listen());
    }

    void windowsRegistrationWritesTheProtocolKeys()
    {
        QTemporaryDir dir;
        QSettings classKey(dir.filePath(QStringLiteral("fourclip.ini")), QSettings::IniFormat);
        const QString exe = QStringLiteral("C:/Program Files/4clip/4clip.exe");

        QVERIFY(UrlSchemeRegistration::write(classKey, exe));

        QCOMPARE(classKey.value(QStringLiteral(".")).toString(), QStringLiteral("URL:4clip"));
        QVERIFY(classKey.contains(QStringLiteral("URL Protocol")));
        // O link vai entre aspas: é um argumento só, mesmo com espaços.
        const QString command = classKey.value(QStringLiteral("shell/open/command/.")).toString();
        QCOMPARE(command, UrlSchemeRegistration::openCommand(exe));
        QVERIFY(command.endsWith(QStringLiteral(" \"%1\"")));
        QVERIFY(command.startsWith(QLatin1Char('"')));
        // Já registrado: nada é escrito de novo. Outro executável troca o comando.
        QVERIFY(!UrlSchemeRegistration::write(classKey, exe));
        QVERIFY(UrlSchemeRegistration::write(classKey, QStringLiteral("D:/4clip/4clip.exe")));
    }
};

QTEST_GUILESS_MAIN(TestLinkRelay)
#include "tst_linkrelay.moc"
