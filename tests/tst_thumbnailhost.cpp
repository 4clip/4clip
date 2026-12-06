#include "FakeEngine.h"
#include "ThumbnailHost.h"
#include "ThumbnailView.h"

#include <QQuickWindow>
#include <QTest>

#include <algorithm>
#include <memory>
#include <vector>

using namespace fourclip;
using namespace fourclip::test;

// ThumbnailHost: as views entram e saem em rajadas (troca de aba, cartão que muda de cena). O
// motor recebe um pedido só, na volta do laço de eventos, e nenhum quando as chaves não mudaram.
class TestThumbnailHost : public QObject
{
    Q_OBJECT

private:
    FakeEngine engine;
    std::unique_ptr<ThumbnailHost> host;
    std::unique_ptr<QQuickWindow> window;

    std::unique_ptr<ThumbnailView> cardFor(int inputId)
    {
        auto view = std::make_unique<ThumbnailView>();
        view->setTarget(VideoTarget::Input);
        view->setInputId(inputId);
        view->setParentItem(window->contentItem());
        view->setHost(host.get());
        return view;
    }

private slots:
    void init()
    {
        engine.thumbnails = true;
        engine.thumbnailKeys.clear();
        host = std::make_unique<ThumbnailHost>(&engine);
        window = std::make_unique<QQuickWindow>();
    }

    void cleanup()
    {
        window.reset();
        host.reset();
    }

    // Falhava antes: um setThumbnailKeys por cartão (cada um entra no contexto gráfico da libobs).
    void aTabFullOfCardsAsksTheEngineOnce()
    {
        std::vector<std::unique_ptr<ThumbnailView>> cards;
        for (int id = 1; id <= 6; ++id)
            cards.push_back(cardFor(id));
        QVERIFY(engine.thumbnailKeys.isEmpty());
        QTRY_COMPARE(engine.thumbnailKeys.size(), 1);
        QCOMPARE(engine.thumbnailKeys.constLast(), (QList<int>{1, 2, 3, 4, 5, 6}));
    }

    // Falhava antes: sair e voltar na mesma chave apagava e recriava as texturas do motor.
    void leavingAndComingBackOnTheSameKeyAsksNothing()
    {
        const std::unique_ptr<ThumbnailView> card = cardFor(3);
        QTRY_COMPARE(engine.thumbnailKeys.size(), 1);
        card->setVisible(false);
        card->setVisible(true);
        QTest::qWait(20);
        QCOMPARE(engine.thumbnailKeys.size(), 1);
    }

    void requestedKeysGoOutRightAwayWithThePendingViews()
    {
        const std::unique_ptr<ThumbnailView> card = cardFor(2);
        host->setRequestedKeys(this, {ProgramThumbnailKey});
        QCOMPARE(engine.thumbnailKeys.size(), 1);
        QList<int> expected{ProgramThumbnailKey, 2};
        std::sort(expected.begin(), expected.end());
        QCOMPARE(engine.thumbnailKeys.constLast(), expected);
        QTest::qWait(20);
        QCOMPARE(engine.thumbnailKeys.size(), 1); // o pedido pendente das views já foi junto
    }
};

QTEST_MAIN(TestThumbnailHost)
#include "tst_thumbnailhost.moc"
