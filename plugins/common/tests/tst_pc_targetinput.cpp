#include "TargetInput.h"

#include <QTest>

using namespace fourclip;
using namespace fourclip::plugincommon;

// O input em que uma ação de plugin age (Placar, Bíblia): o pedido, o do plugin no ar ou o
// primeiro da grade.
class TargetInputTest : public QObject
{
    Q_OBJECT

private slots:
    void requestedInputMustBeOwn()
    {
        QCOMPARE(targetInput(2, {}, {1, 2}), InputId(2));
        QCOMPARE(targetInput(7, {1}, {1, 2}), NoInput);
    }

    void withoutRequestTheOwnInputOnAirWins()
    {
        QCOMPARE(targetInput(NoInput, {9, 2, 1}, {1, 2}), InputId(2)); // 9 é de outro plugin
    }

    void nothingOnAirFallsBackToTheFirstOwn()
    {
        QCOMPARE(targetInput(NoInput, {9}, {3, 1}), InputId(3));
        QCOMPARE(targetInput(NoInput, {9}, {}), NoInput);
    }
};

QTEST_GUILESS_MAIN(TargetInputTest)
#include "tst_pc_targetinput.moc"
