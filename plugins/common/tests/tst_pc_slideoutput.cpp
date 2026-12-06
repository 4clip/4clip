#include "FakeHost.h"
#include "FrameRenderQueue.h"
#include "SlideOutput.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QSemaphore>
#include <QTest>
#include <QThread>

using namespace fourclip;
using namespace fourclip::plugincommon;

namespace {

constexpr InputId First = 1;
constexpr InputId Second = 2;

QImage filled(QColor color)
{
    QImage image(4, 4, QImage::Format_ARGB32_Premultiplied);
    image.fill(color);
    return image;
}

Slide stanza(const QString &text)
{
    Slide slide;
    slide.text = text;
    return slide;
}

} // namespace

// A tela do Hinário e da Bíblia com o motor que recebe o quadro em memória (a libobs): desenhada
// fora da thread do Qt e entregue sem PNG. Antes, cada estrofe era desenhada, codificada em PNG e
// gravada no disco na thread da interface, e a libobs lia o PNG dentro do tick de vídeo.
class TestSlideOutput : public QObject
{
    Q_OBJECT

private slots:
    void queueDeliversOnTheQtThreadInOrder()
    {
        QList<QPair<InputId, QColor>> delivered;
        FrameRenderQueue queue([&](InputId input, const QImage &image) {
            QCOMPARE(QThread::currentThread(), qApp->thread());
            delivered.append({input, image.pixelColor(0, 0)});
        });
        queue.request(First, [] { return filled(Qt::red); });
        queue.request(Second, [] { return filled(Qt::green); });
        QTRY_VERIFY(queue.isIdle());
        QCOMPARE(delivered, (QList<QPair<InputId, QColor>>{{First, Qt::red}, {Second, Qt::green}}));
    }

    // O operador passa estrofes depressa: os pedidos que ainda esperam dão lugar ao mais novo.
    void waitingRequestIsReplacedByTheNewest()
    {
        QSemaphore gate;
        QList<QColor> delivered;
        FrameRenderQueue queue([&](InputId, const QImage &image) { delivered.append(image.pixelColor(0, 0)); });
        queue.request(First, [&] {
            gate.acquire(); // segura o primeiro desenho até os outros pedidos chegarem
            return filled(Qt::red);
        });
        queue.request(First, [] { return filled(Qt::green); });
        queue.request(First, [] { return filled(Qt::blue); });
        gate.release();
        QTRY_VERIFY(queue.isIdle());
        QCOMPARE(delivered, (QList<QColor>{Qt::red, Qt::blue}));
    }

    // Input removido: o desenho dele em andamento não chega ao host.
    void cancelledDrawingIsNotDelivered()
    {
        QSemaphore gate;
        QList<InputId> delivered;
        FrameRenderQueue queue([&](InputId input, const QImage &) { delivered.append(input); });
        queue.request(First, [&] {
            gate.acquire();
            return filled(Qt::red);
        });
        queue.request(Second, [] { return filled(Qt::green); });
        queue.cancel(First);
        gate.release();
        QTRY_VERIFY(queue.isIdle());
        QCOMPARE(delivered, QList<InputId>{Second});
    }

    void imageGoesInMemoryWithoutPng()
    {
        test::FakeHost host;
        host.frameImagesAccepted = true;
        host.projectFrame = QSize(1280, 720);
        SlideOutput output(&host, host.dir.filePath(QStringLiteral("frames")));
        output.show(First, {}, stanza(QStringLiteral("Castelo forte")), {});
        QTRY_VERIFY(host.frameImages.contains(First));
        QCOMPARE(host.frameImages.value(First).size(), QSize(1280, 720)); // a resolução do projeto
        QVERIFY(host.frames.isEmpty());
        QVERIFY(QDir(host.dir.filePath(QStringLiteral("frames"))).entryList({QStringLiteral("*.png")}).isEmpty());
    }

    // Sem o motor que aceita imagens (o simulado, plugins em outro processo), o PNG de antes.
    void withoutImageSupportThePngStays()
    {
        test::FakeHost host;
        SlideOutput output(&host, host.dir.filePath(QStringLiteral("frames")));
        output.show(First, {}, stanza(QStringLiteral("Castelo forte")), {});
        QVERIFY(QFileInfo::exists(host.frames.value(First)));
        QVERIFY(host.frameImages.isEmpty());
    }

    void forgottenInputGetsNoLateImage()
    {
        test::FakeHost host;
        host.frameImagesAccepted = true;
        SlideOutput output(&host, host.dir.filePath(QStringLiteral("frames")));
        output.show(First, {}, stanza(QStringLiteral("Castelo forte")), {});
        output.forget(First);
        output.show(Second, {}, stanza(QStringLiteral("Grandioso és tu")), {});
        QTRY_VERIFY(host.frameImages.contains(Second));
        QVERIFY(!host.frameImages.contains(First));
    }
};

QTEST_MAIN(TestSlideOutput)
#include "tst_pc_slideoutput.moc"
