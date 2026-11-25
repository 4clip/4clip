#include "DisplayHost.h"
#include "FakeEngine.h"
#include "VideoSurface.h"

#include <QQuickWindow>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

// Janela nativa de vídeo: o display do motor precisa sair antes da janela nativa sumir,
// senão a thread gráfica da libobs desenha numa NSView liberada e o app cai.
class TestVideoSurface : public QObject
{
    Q_OBJECT

private slots:
    void closingTheWindowDropsTheDisplayImmediately()
    {
        FakeEngine engine;
        engine.displays = true;
        DisplayHost host(&engine, nullptr, DisplayHost::Windows::AnyPlatform);
        QQuickWindow window;
        window.resize(400, 300);
        VideoSurface surface;
        surface.setParentItem(window.contentItem()); // como o QML faz: item pronto, depois o pai
        surface.setSize(QSizeF(200, 100));
        surface.setHost(&host);

        window.show();
        QTRY_COMPARE(engine.liveDisplays.size(), 1);

        window.close(); // o Qt destrói as superfícies nativas filhas aqui mesmo

        QVERIFY2(engine.liveDisplays.isEmpty(), "display ainda vivo depois de a janela nativa sumir");
    }

    void displayComesBackWhenTheWindowReopens()
    {
        FakeEngine engine;
        engine.displays = true;
        DisplayHost host(&engine, nullptr, DisplayHost::Windows::AnyPlatform);
        QQuickWindow window;
        window.resize(400, 300);
        VideoSurface surface;
        surface.setParentItem(window.contentItem()); // como o QML faz: item pronto, depois o pai
        surface.setSize(QSizeF(200, 100));
        surface.setHost(&host);

        window.show();
        QTRY_COMPARE(engine.liveDisplays.size(), 1);
        window.close();
        window.show();

        QTRY_COMPARE(engine.liveDisplays.size(), 1);
        QCOMPARE(engine.lastDisplay, 2);
    }
};

QTEST_MAIN(TestVideoSurface)
#include "tst_videosurface.moc"
