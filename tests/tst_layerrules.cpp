#include <QTest>

// LayerRules (aba Camadas). TODO(aba): testes das regras.
class TestLayerrules : public QObject
{
    Q_OBJECT

private slots:
    void placeholder() { QVERIFY(true); }
};

QTEST_GUILESS_MAIN(TestLayerrules)
#include "tst_layerrules.moc"
