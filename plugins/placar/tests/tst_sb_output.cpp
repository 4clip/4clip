#include "HubFixture.h"

#include "PlacarActions.h"

#include <QFile>
#include <QImage>
#include <QTest>

using namespace fourclip;
using namespace fourclip::placar;
using namespace fourclip::placar::test;

// Saída de cada input Placar: sem obs-browser, um PNG novo a cada mudança e, com o relógio
// correndo, a cada segundo mostrado (o tique é chamado à mão); com obs-browser, a página pedida
// uma vez por input e o PNG só nas mudanças (o relógio corre dentro da página).
class OutputTest : public QObject
{
    Q_OBJECT

private slots:
    void withoutPagesEachChangeWritesAFrame()
    {
        HubFixture f;
        f.addInput(1, draftState());
        const QString first = f.host.frames.value(1);
        QVERIFY(QFile::exists(first));
        QVERIFY(f.run(Actions::HomePlus));
        const QString second = f.host.frames.value(1);
        QVERIFY(second != first);
        QVERIFY(QFile::exists(second));
        QVERIFY(!QFile::exists(first)); // o quadro anterior sai do disco
        QVERIFY(f.host.pages.isEmpty());
        const QImage image(second);
        QCOMPARE(image.size(), QSize(1920, 1080));
        QCOMPARE(qAlpha(image.pixel(1900, 1060)), 0); // barra: fora da caixa é transparente
    }

    void withoutPagesTheRunningClockWritesOneFramePerSecond()
    {
        HubFixture f;
        f.addInput(1, draftState());
        QVERIFY(f.run(Actions::ClockToggle));
        QSignalSpy ticked(f.hub.get(), &MatchHub::clockTicked);
        const QString started = f.host.frames.value(1);
        f.now += 400;
        f.hub->tick(); // ainda 0:00
        QCOMPARE(f.host.frames.value(1), started);
        QCOMPARE(ticked.count(), 0);
        f.now += 700;
        f.hub->tick(); // 0:01
        QVERIFY(f.host.frames.value(1) != started);
        QCOMPARE(ticked.count(), 1);
        const QString oneSecond = f.host.frames.value(1);
        f.now += 100;
        f.hub->tick();
        QCOMPARE(f.host.frames.value(1), oneSecond);
    }

    void pausedClockDoesNotTick()
    {
        HubFixture f;
        f.addInput(1, draftState());
        const QString frame = f.host.frames.value(1);
        f.now += 5000;
        f.hub->tick();
        QCOMPARE(f.host.frames.value(1), frame);
    }

    void withPagesEachInputAsksForItsPageOnce()
    {
        HubFixture f;
        f.host.webPagesShown = true;
        f.addInput(1, draftState());
        f.addInput(2);
        QCOMPARE(f.host.pages.size(), 2);
        const plugin::WebPage page = f.host.pages.value(1);
        QCOMPARE(page.url.host(), QStringLiteral("127.0.0.1"));
        QVERIFY(page.url.path().startsWith(QStringLiteral("/sb/")));
        QCOMPARE(page.size, QSize(1920, 1080));
        QVERIFY(page.transparent);
        QVERIFY(page.url != f.host.pages.value(2).url); // um token por input
        f.host.pages.clear();
        QVERIFY(f.run(Actions::HomePlus));
        QVERIFY(f.host.pages.isEmpty()); // a mesma página: só a mensagem muda
        QVERIFY(!f.host.frames.value(1).isEmpty()); // o PNG fica por baixo, para quando o plugin sair
    }

    void withPagesTheClockRunsInThePageNotInThePng()
    {
        HubFixture f;
        f.host.webPagesShown = true;
        f.addInput(1, draftState());
        QVERIFY(f.run(Actions::ClockToggle));
        const QString frame = f.host.frames.value(1);
        f.now += 1500;
        f.hub->tick();
        QCOMPARE(f.host.frames.value(1), frame);
        QVERIFY(f.run(Actions::HomePlus)); // mudança do jogo: PNG novo
        QVERIFY(f.host.frames.value(1) != frame);
    }

    void countdownStopsAtZero()
    {
        HubFixture f;
        f.addInput(1, draftState(QStringLiteral("futsal")));
        QVERIFY(f.run(Actions::ClockToggle));
        f.now += 20 * 60 * 1000 + 10;
        f.hub->tick();
        QVERIFY(!f.hub->match().clock().running());
        QCOMPARE(f.hub->match().clockDisplayMs(f.now), qint64(0));
        QVERIFY(f.host.statuses.value(1).endsWith(QStringLiteral("relógio parado")));
        QVERIFY(!f.run(Actions::ClockStart)); // já em 0:00
    }

    void fullScreenIsOpaque()
    {
        HubFixture f;
        QVariantMap state = draftState();
        state.insert(QStringLiteral("layout"), QStringLiteral("full"));
        f.addInput(1, state);
        const QImage image(f.host.frames.value(1));
        QCOMPARE(qAlpha(image.pixel(5, 5)), 255);
    }

    void inputThatLeavesDropsItsFrame()
    {
        HubFixture f;
        f.addInput(1, draftState());
        f.addInput(2);
        const QString frame = f.host.frames.value(1);
        f.removeInput(1);
        QVERIFY(!QFile::exists(frame));
    }
};

QTEST_MAIN(OutputTest)
#include "tst_sb_output.moc"
