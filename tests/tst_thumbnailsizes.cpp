#include "Engine.h"
#include "ThumbnailSizes.h"

#include <QTest>

using namespace fourclip;

// Com um painel aberto, a miniatura do preview e do program ocupa o monitor: ela precisa ser
// grande (não ampliada e borrada) e ter a proporção do projeto (não deformada). A dos cartões
// continua pequena.
class TestThumbnailSizes : public QObject
{
    Q_OBJECT

private slots:
    void monitorsAreLargeAndCardsSmall()
    {
        const QSize hd(1920, 1080);
        QCOMPARE(ThumbnailSizes::forKey(ProgramThumbnailKey, hd), QSize(1280, 720));
        QCOMPARE(ThumbnailSizes::forKey(PreviewThumbnailKey, hd), QSize(1280, 720));
        QCOMPARE(ThumbnailSizes::forKey(7, hd), QSize(320, 180));
    }

    void followTheProjectProportion()
    {
        QCOMPARE(ThumbnailSizes::forKey(ProgramThumbnailKey, QSize(1080, 1920)), QSize(720, 1280));
        QCOMPARE(ThumbnailSizes::forKey(3, QSize(1440, 1080)), QSize(320, 240));
        QCOMPARE(ThumbnailSizes::forKey(3, QSize()), QSize(320, 180)); // sem canvas: 16:9
    }

    // Tela comum (Windows a 100%): metade dos pixels de cada lado, até o mínimo do cartão.
    void shrinkOnLowDensityScreens()
    {
        const QSize hd(1920, 1080);
        QCOMPARE(ThumbnailSizes::forKey(ProgramThumbnailKey, hd, 1.0), QSize(640, 360));
        QCOMPARE(ThumbnailSizes::forKey(7, hd, 1.0), QSize(192, 108));
        QCOMPARE(ThumbnailSizes::forKey(ProgramThumbnailKey, hd, 1.5), QSize(960, 540));
        QCOMPARE(ThumbnailSizes::forKey(7, hd, 1.5), QSize(240, 134));
        QCOMPARE(ThumbnailSizes::forKey(7, hd, 3.0), QSize(320, 180)); // nunca acima da Retina
    }
};

QTEST_MAIN(TestThumbnailSizes)
#include "tst_thumbnailsizes.moc"
