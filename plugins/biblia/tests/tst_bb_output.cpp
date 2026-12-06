#include "HubFixture.h"

#include "Actions.h"

#include <QFileInfo>
#include <QTest>

using namespace fourclip;
using namespace fourclip::biblia;
using namespace fourclip::biblia::test;

// Saída de cada input Bíblia: com motor que desenha páginas web, o input pede a página local do
// panel.html uma vez (transparente, 127.0.0.1) e o quadro PNG sai junto (o que fica se o plugin
// for desativado); sem páginas web, só o PNG.
class OutputTest : public QObject
{
    Q_OBJECT

private slots:
    void pageIsAskedOnceAndThePngGoesAlong()
    {
        HubFixture f;
        f.host.webPagesShown = true;
        QVERIFY(f.loadMini());
        f.addInputs(1);
        QVERIFY(f.hub->presentPassage(psalm23()));
        QVERIFY(f.host.pages.contains(1));
        const plugin::WebPage page = f.host.pages.value(1);
        QCOMPARE(page.url.host(), QStringLiteral("127.0.0.1"));
        QVERIFY(page.transparent);
        QCOMPARE(page.size, QSize(1920, 1080));
        QVERIFY(QFileInfo::exists(f.host.frames.value(1)));

        f.host.pages.clear();
        const QString frame = f.host.frames.value(1);
        QVERIFY(f.hub->runAction(Actions::Next, 1));
        QVERIFY(f.host.pages.isEmpty()); // a mesma página: só a mensagem muda
        QVERIFY(f.host.frames.value(1) != frame);
        QVERIFY(QFileInfo::exists(f.host.frames.value(1)));
    }

    // Com a libobs (motor que recebe o quadro em memória), o versículo vai sem PNG.
    void withTheLibobsTheVerseGoesInMemory()
    {
        HubFixture f;
        f.host.frameImagesAccepted = true;
        QVERIFY(f.loadMini());
        f.addInputs(1);
        QVERIFY(f.hub->presentPassage(psalm23()));
        QTRY_VERIFY(f.host.frameImages.contains(1));
        QCOMPARE(f.host.frameImages.value(1).size(), QSize(1920, 1080));
        QVERIFY(f.host.frames.isEmpty());
    }

    void withoutWebPagesOnlyThePng()
    {
        HubFixture f;
        QVERIFY(f.loadMini());
        f.addInputs(1);
        QVERIFY(f.hub->presentPassage(psalm23()));
        QVERIFY(f.host.pages.isEmpty());
        QVERIFY(QFileInfo::exists(f.host.frames.value(1)));
    }
};

QTEST_MAIN(OutputTest)
#include "tst_bb_output.moc"
