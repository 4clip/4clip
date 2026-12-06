#include "ThumbnailTexture.h"

#include <QImage>
#include <QTest>

#include <rhi/qrhi.h>

#include <memory>

using namespace fourclip;

namespace {

QImage frame(QSize size, QColor color)
{
    QImage image(size, QImage::Format_RGB32); // como as miniaturas chegam do motor
    image.fill(color);
    return image;
}

} // namespace

// A textura da miniatura com o QRhi sem placa de vídeo (backend Null): o mesmo tamanho reaproveita
// a textura de GPU, tamanho novo cria outra. Antes, cada quadro (30 por segundo por monitor com um
// painel aberto) criava e soltava uma textura.
class TestThumbnailTexture : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QRhi> rhi;

    void commit(ThumbnailTexture &texture)
    {
        QRhiResourceUpdateBatch *updates = rhi->nextResourceUpdateBatch();
        texture.commitTextureOperations(rhi.get(), updates);
        updates->release();
    }

private slots:
    void initTestCase()
    {
        QRhiNullInitParams params;
        rhi.reset(QRhi::create(QRhi::Null, &params));
        QVERIFY(rhi);
    }

    void cleanupTestCase() { rhi.reset(); }

    void sameSizeReusesTheGpuTexture()
    {
        ThumbnailTexture texture;
        texture.setImage(frame({640, 360}, Qt::red));
        QCOMPARE(texture.textureSize(), QSize(640, 360)); // já antes de subir: o nó monta a geometria
        commit(texture);
        QRhiTexture *first = texture.rhiTexture();
        QVERIFY(first);
        QCOMPARE(first->pixelSize(), QSize(640, 360));

        texture.setImage(frame({640, 360}, Qt::blue));
        commit(texture);
        QCOMPARE(texture.rhiTexture(), first);
    }

    // Monitor redimensionado ou outro formato do projeto: outra textura, do tamanho novo.
    void newSizeGetsANewTexture()
    {
        ThumbnailTexture texture;
        texture.setImage(frame({640, 360}, Qt::red));
        commit(texture);
        const quint64 firstId = texture.rhiTexture()->globalResourceId();
        const qint64 firstKey = texture.comparisonKey();

        texture.setImage(frame({1280, 720}, Qt::red));
        commit(texture);
        QCOMPARE(texture.rhiTexture()->pixelSize(), QSize(1280, 720));
        QVERIFY(texture.rhiTexture()->globalResourceId() != firstId);
        QVERIFY(texture.comparisonKey() != firstKey); // o renderizador a vê como outra textura
    }

    // Sem imagem nova, o desenho seguinte não envia nada nem troca a textura.
    void nothingPendingKeepsTheTexture()
    {
        ThumbnailTexture texture;
        texture.setImage(frame({320, 180}, Qt::green));
        commit(texture);
        QRhiTexture *uploaded = texture.rhiTexture();
        commit(texture);
        QCOMPARE(texture.rhiTexture(), uploaded);
        QVERIFY(!texture.hasAlphaChannel()); // a miniatura é opaca: sem mistura no desenho
    }
};

QTEST_MAIN(TestThumbnailTexture)
#include "tst_thumbnailtexture.moc"
