#include <QTest>

// TriggerController (aba Gatilhos). TODO(aba): testes das regras.
class TestTriggercontroller : public QObject
{
    Q_OBJECT

private slots:
    void placeholder() { QVERIFY(true); }
};

QTEST_GUILESS_MAIN(TestTriggercontroller)
#include "tst_triggercontroller.moc"
