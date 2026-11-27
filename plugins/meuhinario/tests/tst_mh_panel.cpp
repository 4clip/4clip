#include "FakeHost.h"

#include "Actions.h"
#include "LibraryStore.h"
#include "MeuHinarioClient.h"
#include "PresentationHub.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QSignalSpy>
#include <QImage>
#include <QTest>
#include <QWebSocket>

using namespace fourclip;
using namespace fourclip::meuhinario;
using fourclip::plugincommon::test::FakeHost;

namespace {

class NoTransport final : public ApiTransport
{
public:
    void send(const ApiRequest &, const QObject *, TransportCallback) override {}
};

Hymn hymn15()
{
    Hymn hymn;
    hymn.id = 15;
    hymn.number = 15;
    hymn.name = QStringLiteral("Hino de teste");
    hymn.hymnalId = 1;
    hymn.lyric = QStringLiteral("a1\na2\n\n*c1\n*c2");
    return hymn;
}

PresentationSetting lowerThird()
{
    PresentationSetting setting;
    setting.id = 1;
    setting.linesPerSlide = 2;
    setting.style = PresentationSetting::Style::LowerThird;
    return setting;
}

} // namespace

// Letra pelo panel.html do Meu Hinário numa fonte web local: com motor que desenha páginas, o
// input pede a página ao host uma vez (127.0.0.1, transparente) e o estado da tela chega pelo
// WebSocket do servidor local, com `revision` crescente; sem isso, continua o quadro PNG.
class TestPanel : public QObject
{
    Q_OBJECT

private:
    NoTransport m_transport;
    std::unique_ptr<FakeHost> m_host;
    std::unique_ptr<LibraryStore> m_store;
    std::unique_ptr<MeuHinarioClient> m_client;
    std::unique_ptr<HymnSource> m_source;
    std::unique_ptr<PresentationHub> m_hub;

    void present()
    {
        m_host->addInput(1, {{QStringLiteral("setting"), 1}});
        m_hub->syncInputs();
        m_hub->presentHymn(15);
    }

    static QJsonObject parse(const QString &message)
    {
        return QJsonDocument::fromJson(message.toUtf8()).object();
    }

private slots:
    void init()
    {
        m_host = std::make_unique<FakeHost>();
        m_store = std::make_unique<LibraryStore>(m_host->storagePath() + QStringLiteral("/library"));
        m_store->upsertHymn(hymn15());
        m_store->saveSettings({lowerThird()});
        m_client = std::make_unique<MeuHinarioClient>(&m_transport);
        m_source = std::make_unique<HymnSource>(m_client.get(), m_store.get());
        m_hub = std::make_unique<PresentationHub>(m_host.get(), m_source.get(), m_store.get(),
                                                  m_host->storagePath() + QStringLiteral("/frames"));
    }

    void withoutWebPagesTheFrameStays()
    {
        present();
        QVERIFY(m_host->pages.isEmpty());
        QVERIFY(!m_host->frames.value(1).isEmpty());
    }

    void inputAsksForItsLocalPageOnce()
    {
        m_host->webPagesShown = true;
        present();
        const plugin::WebPage page = m_host->pages.value(1);
        QCOMPARE(page.url.scheme(), QStringLiteral("http"));
        QCOMPARE(page.url.host(), QStringLiteral("127.0.0.1"));
        QVERIFY(page.url.port() > 0);
        QVERIFY(page.transparent);
        QCOMPARE(page.size, QSize(1920, 1080));
        m_host->pages.clear();
        QVERIFY(m_hub->runAction(Actions::Next, 1));
        QVERIFY(m_host->pages.isEmpty()); // a mesma página: só a mensagem muda
    }

    // Quadro e página na resolução do projeto (PluginHost::frameSize), não em 1920×1080 fixo: o
    // motor ampliaria (borrando) um projeto 4K e deformaria um vertical.
    void frameAndPageFollowTheProjectResolution()
    {
        m_host->webPagesShown = true;
        m_host->projectFrame = QSize(1080, 1920);
        present();
        QCOMPARE(m_host->pages.value(1).size, QSize(1080, 1920));
        QCOMPARE(QImage(m_host->frames.value(1)).size(), QSize(1080, 1920));
    }

    // Trocou a resolução: a página é pedida de novo no tamanho novo, uma vez.
    void newResolutionAsksForThePageAgain()
    {
        m_host->webPagesShown = true;
        present();
        const QUrl url = m_host->pages.value(1).url;
        const int requests = m_host->pageRequests;
        m_host->projectFrame = QSize(3840, 2160);
        m_hub->redrawAll();
        QCOMPARE(m_host->pageRequests, requests + 1);
        QCOMPARE(m_host->pages.value(1).size, QSize(3840, 2160));
        QCOMPARE(m_host->pages.value(1).url, url); // o mesmo endereço: só o tamanho muda
        m_hub->redrawAll();
        QCOMPARE(m_host->pageRequests, requests + 1);
    }

    // O host volta ao quadro quando o plugin é desativado: ele precisa existir também com a página.
    void pageModeStillLeavesAFrameBehind()
    {
        m_host->webPagesShown = true;
        present();
        QVERIFY(m_host->pages.contains(1));
        QVERIFY(!m_host->frames.value(1).isEmpty());
    }

    void serverGivesThePanelAndRefusesOtherPaths()
    {
        m_host->webPagesShown = true;
        present();
        const QUrl url = m_host->pages.value(1).url;
        QNetworkAccessManager network;
        std::unique_ptr<QNetworkReply> panel(network.get(QNetworkRequest(url)));
        QTRY_VERIFY(panel->isFinished());
        QCOMPARE(panel->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt(), 200);
        QVERIFY(panel->readAll().contains("id=\"lyric\""));

        QUrl other = url;
        other.setPath(QStringLiteral("/panel/token-que-nao-existe"));
        std::unique_ptr<QNetworkReply> missing(network.get(QNetworkRequest(other)));
        QTRY_VERIFY(missing->isFinished());
        QCOMPARE(missing->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt(), 404);
    }

    void stateArrivesByWebSocketWithGrowingRevision()
    {
        m_host->webPagesShown = true;
        present();
        QUrl url = m_host->pages.value(1).url;
        url.setScheme(QStringLiteral("ws"));
        url.setPath(url.path() + QStringLiteral("/ws"));
        QWebSocket socket;
        QSignalSpy messages(&socket, &QWebSocket::textMessageReceived);
        socket.open(url);
        QTRY_COMPARE(messages.size(), 1); // conexão nova recebe o estado atual na hora
        const QJsonObject first = parse(messages.at(0).at(0).toString());
        QCOMPARE(first.value(QStringLiteral("type")).toString(), QStringLiteral("state"));
        QCOMPARE(first.value(QStringLiteral("text")).toString(), QStringLiteral("a1\na2"));
        QCOMPARE(first.value(QStringLiteral("style")).toString(), QStringLiteral("lower-third"));

        QVERIFY(m_hub->runAction(Actions::Next, 1));
        QTRY_COMPARE(messages.size(), 2);
        const QJsonObject second = parse(messages.at(1).at(0).toString());
        QCOMPARE(second.value(QStringLiteral("text")).toString(), QStringLiteral("c1\nc2"));
        QCOMPARE(second.value(QStringLiteral("session")), first.value(QStringLiteral("session")));
        QVERIFY(second.value(QStringLiteral("revision")).toInt() > first.value(QStringLiteral("revision")).toInt());
    }

    void removedInputClosesItsPage()
    {
        m_host->webPagesShown = true;
        present();
        QUrl url = m_host->pages.value(1).url;
        url.setScheme(QStringLiteral("ws"));
        url.setPath(url.path() + QStringLiteral("/ws"));
        QWebSocket socket;
        QSignalSpy messages(&socket, &QWebSocket::textMessageReceived);
        socket.open(url);
        QTRY_COMPARE(messages.size(), 1);
        m_host->refs.clear();
        m_hub->syncInputs();
        QTRY_COMPARE(socket.state(), QAbstractSocket::UnconnectedState);
    }
};

QTEST_MAIN(TestPanel)
#include "tst_mh_panel.moc"
