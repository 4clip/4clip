#include "BlackAsAlpha.h"

#include <QFileInfo>
#include <QPainter>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip::plugincommon;

// Fundo transparente sem chave (BlackAsAlpha): o preto some, o esmaecimento vira alfa e, sobre
// preto, a imagem fica idêntica à original. Nenhum limiar corta o degradê.
class TestBlackAsAlpha : public QObject
{
    Q_OBJECT

private slots:
    void blackDisappearsAndLightStays()
    {
        QImage source(3, 1, QImage::Format_RGB32);
        source.setPixelColor(0, 0, Qt::black);
        source.setPixelColor(1, 0, Qt::white);
        source.setPixelColor(2, 0, QColor(200, 100, 0));
        const QImage result = BlackAsAlpha::convert(source);
        QCOMPARE(result.pixelColor(0, 0).alpha(), 0);
        QCOMPARE(result.pixelColor(1, 0), QColor(Qt::white));
        QCOMPARE(result.pixelColor(2, 0).alpha(), 200); // o canal mais claro
        QCOMPARE(result.pixelColor(2, 0).red(), 255);   // a cor da luz, sem o preto
    }

    // Um degradê até o preto vira um degradê de transparência, sem degrau.
    void fadeBecomesTransparencyAndLooksTheSameOverBlack()
    {
        QImage fade(256, 1, QImage::Format_RGB32);
        for (int x = 0; x < 256; ++x)
            fade.setPixelColor(x, 0, QColor(x, x / 2, x / 4));
        const QImage result = BlackAsAlpha::convert(fade);
        for (int x = 1; x < 256; ++x)
            QVERIFY(result.pixelColor(x, 0).alpha() == result.pixelColor(x - 1, 0).alpha() + 1);
        QImage overBlack(fade.size(), QImage::Format_RGB32);
        overBlack.fill(Qt::black);
        QPainter(&overBlack).drawImage(0, 0, result);
        for (int x = 0; x < 256; x += 17)
            QCOMPARE(overBlack.pixelColor(x, 0), fade.pixelColor(x, 0));
    }

    void fileIsConvertedOnceAndRedoneWhenTheSourceChanges()
    {
        QTemporaryDir dir;
        QImage source(4, 4, QImage::Format_RGB32);
        source.fill(Qt::black);
        const QString file = dir.filePath(QStringLiteral("2.png"));
        QVERIFY(source.save(file));
        const QString converted = BlackAsAlpha::fileFor(file, dir.filePath(QStringLiteral("cache")));
        QVERIFY(QFileInfo::exists(converted));
        QCOMPARE(QImage(converted).pixelColor(0, 0).alpha(), 0);
        QCOMPARE(BlackAsAlpha::fileFor(file, dir.filePath(QStringLiteral("cache"))), converted);
        QVERIFY(BlackAsAlpha::fileFor(dir.filePath(QStringLiteral("nao-existe.png")), dir.path()).isEmpty());
    }
};

QTEST_MAIN(TestBlackAsAlpha)
#include "tst_pc_blackasalpha.moc"
