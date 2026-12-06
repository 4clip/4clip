#include "BlackFade.h"

#include <QTest>

using namespace fourclip;

// O preto do FTB anda pelo tempo do vídeo (ObsBlackFade): estas são as regras do caminho.
class TestBlackFade : public QObject
{
    Q_OBJECT

private slots:
    void startsWithoutBlack()
    {
        const BlackFade fade;
        QCOMPARE(fade.level(), 0.0);
        QVERIFY(fade.settled());
    }

    void fadesToBlackInHalfASecond()
    {
        BlackFade fade;
        fade.fadeTo(1.0);
        QCOMPARE(fade.level(), 0.0);
        fade.advance(BlackFade::DurationMs / 2);
        QCOMPARE(fade.level(), 0.5); // InOutQuad passa pelo meio na metade do tempo
        QVERIFY(!fade.settled());
        fade.advance(BlackFade::DurationMs);
        QCOMPARE(fade.level(), 1.0);
        QVERIFY(fade.settled());
    }

    // Começa e termina devagar, como a animação da interface que ele substitui.
    void easesInAndOut()
    {
        BlackFade fade;
        fade.fadeTo(1.0);
        fade.advance(BlackFade::DurationMs / 10);
        QVERIFY(fade.level() < 0.1);
        fade.advance(BlackFade::DurationMs * 8 / 10);
        QVERIFY(fade.level() > 0.9);
    }

    // FTB apertado de novo no meio: volta do nível atual, sem pular para o preto inteiro.
    void reversingMidwayStartsFromTheCurrentLevel()
    {
        BlackFade fade;
        fade.fadeTo(1.0);
        fade.advance(BlackFade::DurationMs / 2);
        fade.fadeTo(0.0);
        QCOMPARE(fade.level(), 0.5);
        fade.advance(BlackFade::DurationMs);
        QCOMPARE(fade.level(), 0.0);
    }

    // Um tick atrasado (a thread de vídeo esperou) não passa do fim nem volta no tempo.
    void largeOrNegativeStepsStayInRange()
    {
        BlackFade fade;
        fade.fadeTo(1.0);
        fade.advance(-100.0);
        QCOMPARE(fade.level(), 0.0);
        fade.advance(60000.0);
        QCOMPARE(fade.level(), 1.0);
    }
};

QTEST_GUILESS_MAIN(TestBlackFade)
#include "tst_blackfade.moc"
