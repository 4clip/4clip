#include "Engine.h"
#include "ThumbnailRotation.h"

#include <QTest>

using namespace fourclip;

// Com muitos inputs, os cartões revezam entre os ciclos; program, preview e rascunho, não.
class TestThumbnailRotation : public QObject
{
    Q_OBJECT

private slots:
    void fewCardsAllEveryCycle()
    {
        ThumbnailRotation rotation(4);
        const QList<int> keys{1, 2, 3};
        QCOMPARE(rotation.next(keys), keys);
        QCOMPARE(rotation.next(keys), keys);
    }

    void manyCardsTakeTurns()
    {
        ThumbnailRotation rotation(2);
        const QList<int> keys{1, 2, 3, 4, 5};
        QCOMPARE(rotation.next(keys), (QList<int>{1, 2}));
        QCOMPARE(rotation.next(keys), (QList<int>{3, 4}));
        QCOMPARE(rotation.next(keys), (QList<int>{1, 5})); // na ordem das chaves
        QCOMPARE(rotation.next(keys), (QList<int>{2, 3}));
    }

    // Program e preview no lugar do vídeo (diálogo aberto): entram todo ciclo, no ritmo rápido;
    // os cartões continuam a 5 por segundo, revezando.
    void fixedKeysEveryCycleCardsAtTheirPace()
    {
        ThumbnailRotation rotation(1);
        const QList<int> keys{PreviewThumbnailKey, ProgramThumbnailKey, 1, 2};
        const QList<int> monitors{PreviewThumbnailKey, ProgramThumbnailKey};
        QCOMPARE(rotation.next(keys), monitors + QList<int>{1}); // o primeiro ciclo leva cartão
        for (int cycle = 1; cycle < ThumbnailRotation::CyclesPerCard; ++cycle)
            QCOMPARE(rotation.next(keys), monitors);
        QCOMPARE(rotation.next(keys), monitors + QList<int>{2});
    }

    void intervalFollowsTheFixedKeys()
    {
        QCOMPARE(ThumbnailRotation::intervalFor({1, 2}), ThumbnailRotation::CardIntervalMs);
        QCOMPARE(ThumbnailRotation::intervalFor({}), ThumbnailRotation::CardIntervalMs);
        QCOMPARE(ThumbnailRotation::intervalFor({ProgramThumbnailKey, 1}), ThumbnailRotation::MonitorIntervalMs);
        QCOMPARE(ThumbnailRotation::intervalFor({DraftThumbnailKey}), ThumbnailRotation::MonitorIntervalMs);
    }

    // Um input saiu no meio da rodada: o revezamento continua sem pular nem travar.
    void survivesKeysShrinking()
    {
        ThumbnailRotation rotation(2);
        QCOMPARE(rotation.next({1, 2, 3, 4}), (QList<int>{1, 2}));
        QCOMPARE(rotation.next({1, 2}), (QList<int>{1, 2}));
        QCOMPARE(rotation.next({}), QList<int>{});
        QCOMPARE(rotation.next({7}), QList<int>{7});
    }
};

QTEST_GUILESS_MAIN(TestThumbnailRotation)
#include "tst_thumbnailrotation.moc"
