#include "QrCode.h"
#include "QrCodeView.h"

#include <QImage>
#include <QTest>

#import <CoreImage/CoreImage.h>
#import <Foundation/Foundation.h>

using namespace fourclip;

namespace {

// Lê o QR com o leitor do próprio macOS (CIDetector, CoreImage): o mesmo tipo de leitor que a
// câmera do celular usa. Vazio se não achou nenhum.
QString decode(const QImage &image)
{
    @autoreleasepool {
        CGImageRef cgImage = image.convertToFormat(QImage::Format_ARGB32).toCGImage();
        CIImage *ciImage = [CIImage imageWithCGImage:cgImage];
        CIDetector *detector = [CIDetector detectorOfType:CIDetectorTypeQRCode
                                                  context:nil
                                                  options:@{CIDetectorAccuracy: CIDetectorAccuracyHigh}];
        NSArray<CIFeature *> *features = [detector featuresInImage:ciImage];
        CGImageRelease(cgImage);
        for (CIFeature *feature in features) {
            if ([feature isKindOfClass:[CIQRCodeFeature class]])
                return QString::fromNSString(static_cast<CIQRCodeFeature *>(feature).messageString);
        }
        return {};
    }
}

QString textOfLength(int length)
{
    QString text = QStringLiteral("fourclip://pair?host=192.168.0.10&port=4600&code=482913&name=");
    for (int index = 0; text.size() < length; ++index)
        text.append(QChar(u'a' + index % 26));
    return text.left(length);
}

} // namespace

// Ida e volta: o QR que o 4clip gera é lido pelo CIDetector do macOS com o mesmo texto, em todas
// as versões (1 a 10), com cada uma das 8 máscaras e com a que a penalidade escolhe.
class TestQrDecode : public QObject
{
    Q_OBJECT

private slots:
    void roundTripsEveryVersion_data()
    {
        QTest::addColumn<int>("length");
        for (int length : {1, 14, 20, 26, 40, 42, 60, 84, 100, 106, 122, 150, 152, 180, 200, 213})
            QTest::addRow("%d bytes", length) << length;
    }
    void roundTripsEveryVersion()
    {
        QFETCH(int, length);
        const QString text = textOfLength(length);
        const std::optional<QrCode> code = QrCode::encode(text.toUtf8());
        QVERIFY(code);
        QCOMPARE(decode(QrCodeView::render(*code, 6)), text);
    }

    void roundTripsEveryMask_data()
    {
        QTest::addColumn<int>("mask");
        QTest::addColumn<int>("length");
        for (int mask = 0; mask < QrCode::MaskCount; ++mask) {
            QTest::addRow("máscara %d, versão 2", mask) << mask << 20;
            QTest::addRow("máscara %d, versão 7", mask) << mask << 110; // com o bloco de versão
        }
    }
    void roundTripsEveryMask()
    {
        QFETCH(int, mask);
        QFETCH(int, length);
        const QString text = textOfLength(length);
        const std::optional<QrCode> code = QrCode::encodeWithMask(text.toUtf8(), mask);
        QVERIFY(code);
        QCOMPARE(decode(QrCodeView::render(*code, 6)), text);
    }

    void pairingLinkWithAccentsRoundTrips()
    {
        const QString link = QStringLiteral(
            "fourclip://pair?host=192.168.0.10&port=4600&code=482913&name=MacBook%20da%20m%C3%ADdia&http=4601");
        QCOMPARE(decode(QrCodeView::render(*QrCode::encode(link.toUtf8()), 4)), link);
    }

    // Para conferir uma captura da tela: FOURCLIP_QR_DECODE_FILE=<png> imprime o texto lido e
    // FOURCLIP_QR_EXPECT (opcional) é o texto esperado. Sem a variável, pula.
    void decodesAScreenshot()
    {
        const QString file = qEnvironmentVariable("FOURCLIP_QR_DECODE_FILE");
        if (file.isEmpty())
            QSKIP("Sem FOURCLIP_QR_DECODE_FILE.");
        const QImage image(file);
        QVERIFY2(!image.isNull(), qPrintable(file));
        const QString text = decode(image);
        qInfo().noquote() << "QR lido:" << text;
        QVERIFY(!text.isEmpty());
        const QString expected = qEnvironmentVariable("FOURCLIP_QR_EXPECT");
        if (!expected.isEmpty())
            QCOMPARE(text, expected);
    }
};

QTEST_MAIN(TestQrDecode)
#include "tst_qrdecode.moc"
