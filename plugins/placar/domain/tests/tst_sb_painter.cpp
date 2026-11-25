#include "BarPainter.h"
#include "ScoreboardPainter.h"
#include "TeamColors.h"

#include <QTest>

using namespace fourclip::placar;

namespace {

const QSize FullHd(1920, 1080);

ScoreboardView footballView()
{
    ScoreboardView view;
    view.periodLabel = QStringLiteral("2º tempo");
    view.periodShort = QStringLiteral("2T");
    view.teams = {TeamView {QStringLiteral("Mocidade Sede"), QStringLiteral("SED"),
                            TeamColors::colorOf(QStringLiteral("red")), TeamScore {2, 0, 0}},
                  TeamView {QStringLiteral("Mocidade Vila Nova"), QStringLiteral("VNV"),
                            TeamColors::colorOf(QStringLiteral("blue")), TeamScore {1, 0, 0}}};
    view.clockMs = 4032000;
    view.clockVisible = true;
    view.running = true;
    view.added = 3;
    return view;
}

ScoreboardView volleyballView()
{
    ScoreboardView view = footballView();
    view.periodShort = QStringLiteral("SET 3");
    view.clockVisible = false;
    view.added = 0;
    view.usesSets = true;
    view.setScores = {{25, 20}, {18, 25}};
    return view;
}

ScoreboardLook bar(ScoreboardLook::Corner corner)
{
    return ScoreboardLook {ScoreboardLook::Layout::Bar, corner};
}

} // namespace

// Desenho em QImage: barra transparente fora da caixa, tela cheia opaca, posições e vôlei.
class TestScoreboardPainter : public QObject
{
    Q_OBJECT

private slots:
    void barIsTransparentOutsideTheBox()
    {
        const QImage image = ScoreboardPainter::render(footballView(), bar(ScoreboardLook::Corner::TopLeft), FullHd);
        QCOMPARE(image.size(), FullHd);
        QVERIFY(image.hasAlphaChannel());
        QCOMPARE(qAlpha(image.pixel(0, 0)), 0);
        QCOMPARE(qAlpha(image.pixel(960, 1000)), 0);
        const QRect box = BarPainter::box(footballView(), ScoreboardLook::Corner::TopLeft, FullHd);
        QCOMPARE(box.left(), BarPainter::SideMargin);
        QCOMPARE(box.top(), BarPainter::TopMargin);
        QCOMPARE(box.height(), BarPainter::RowHeight);
        const QColor stripe = image.pixelColor(box.left() + 3, box.top() + box.height() / 2);
        QCOMPARE(stripe.alpha(), 255);
        QCOMPARE(stripe.rgb(), TeamColors::colorOf(QStringLiteral("red")).rgb());
    }

    void fullScreenIsOpaque()
    {
        const ScoreboardLook look {ScoreboardLook::Layout::FullScreen, ScoreboardLook::Corner::TopLeft};
        const QImage image = ScoreboardPainter::render(footballView(), look, FullHd);
        QCOMPARE(image.size(), FullHd);
        QCOMPARE(qAlpha(image.pixel(0, 0)), 255);
        QCOMPARE(qAlpha(image.pixel(1919, 1079)), 255);
    }

    void barFollowsTheChosenCorner()
    {
        const ScoreboardView view = footballView();
        const QRect left = BarPainter::box(view, ScoreboardLook::Corner::TopLeft, FullHd);
        const QRect center = BarPainter::box(view, ScoreboardLook::Corner::TopCenter, FullHd);
        const QRect right = BarPainter::box(view, ScoreboardLook::Corner::TopRight, FullHd);
        QVERIFY(qAbs(left.width() - right.width()) <= 1);
        QVERIFY(qAbs(center.center().x() - FullHd.width() / 2) <= 1);
        QVERIFY(qAbs(right.x() + right.width() - (FullHd.width() - BarPainter::SideMargin)) <= 1);
        QCOMPARE(right.top(), BarPainter::TopMargin);

        const QImage image = ScoreboardPainter::render(view, bar(ScoreboardLook::Corner::TopRight), FullHd);
        QCOMPARE(qAlpha(image.pixel(BarPainter::SideMargin + 3, BarPainter::TopMargin + 10)), 0);
        QVERIFY(qAlpha(image.pixel(right.right() - 3, right.center().y())) > 200); // fundo da barra, quase opaco
    }

    void barScalesWithTheImageHeight()
    {
        const QRect box = BarPainter::box(footballView(), ScoreboardLook::Corner::TopLeft, QSize(1280, 720));
        QVERIFY(qAbs(box.left() - 64) <= 1); // 96 × 720/1080
        QVERIFY(qAbs(box.top() - 36) <= 1);  // 54 × 720/1080
        QVERIFY(qAbs(box.height() - 43) <= 1);
    }

    void volleyballBarHasTwoRows()
    {
        const QRect sets = BarPainter::box(volleyballView(), ScoreboardLook::Corner::TopLeft, FullHd);
        QCOMPARE(sets.height(), 2 * BarPainter::SetRowHeight);
        const QImage image
            = ScoreboardPainter::render(volleyballView(), bar(ScoreboardLook::Corner::TopLeft), FullHd);
        const QColor homeStripe = image.pixelColor(sets.left() + 3, sets.top() + BarPainter::SetRowHeight / 2);
        const QColor awayStripe
            = image.pixelColor(sets.left() + 3, sets.top() + BarPainter::SetRowHeight + BarPainter::SetRowHeight / 2);
        QCOMPARE(homeStripe.rgb(), TeamColors::colorOf(QStringLiteral("red")).rgb());
        QCOMPARE(awayStripe.rgb(), TeamColors::colorOf(QStringLiteral("blue")).rgb());
    }

    void emptySizeGivesAnEmptyImage()
    {
        QVERIFY(ScoreboardPainter::render(footballView(), bar(ScoreboardLook::Corner::TopLeft), QSize()).isNull());
        QVERIFY(BarPainter::box(footballView(), ScoreboardLook::Corner::TopLeft, QSize()).isNull());
    }
};

QTEST_MAIN(TestScoreboardPainter)
#include "tst_sb_painter.moc"
