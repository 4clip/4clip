#include "SlideCache.h"
#include "SlideDeck.h"
#include "SlidePageFolder.h"

#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QPainter>
#include <QPdfWriter>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <atomic>

using namespace fourclip;

class TestSlideDeck : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir folder;

    // PDF de 3 páginas desenhado pelo próprio teste (só retângulos, sem fontes).
    QString makePdf() const
    {
        const QString path = folder.filePath(QStringLiteral("culto.pdf"));
        QPdfWriter writer(path);
        writer.setPageSize(QPageSize(QPageSize::A4));
        QPainter painter(&writer);
        for (int page = 0; page < 3; ++page) {
            if (page > 0)
                writer.newPage();
            painter.fillRect(QRect(100, 100, 2000, 1000), QColor(30 * page, 80, 160));
        }
        painter.end();
        return path;
    }

    static bool saveBlankPage(const QString &path)
    {
        QImage page(QSize(160, 90), QImage::Format_RGB32);
        page.fill(Qt::white);
        return page.save(path, "PNG");
    }

private slots:
    void initTestCase()
    {
        // Cache isolado do cache real do app.
        QStandardPaths::setTestModeEnabled(true);
    }

    void countsPages()
    {
        QCOMPARE(SlideDeck::pageCount(makePdf()), 3);
        QCOMPARE(SlideDeck::pageCount(folder.filePath(QStringLiteral("nao-existe.pdf"))), 0);
    }

    void rendersEveryPageToFittingImages()
    {
        QString error;
        const QStringList pages = SlideDeck::renderPages(makePdf(), QSize(1920, 1080), &error);

        QVERIFY2(error.isEmpty(), qPrintable(error));
        QCOMPARE(pages.size(), 3);
        const QImage first(pages.constFirst());
        QVERIFY(!first.isNull());
        QVERIFY(first.width() <= 1920 && first.height() <= 1080);
        QCOMPARE(first.height(), 1080); // A4 em pé: a altura limita
    }

    void secondRenderUsesCache()
    {
        const QString pdf = makePdf();
        QString error;
        const QStringList first = SlideDeck::renderPages(pdf, QSize(1280, 720), &error);
        const QDateTime written = QFileInfo(first.constFirst()).lastModified();

        const QStringList again = SlideDeck::renderPages(pdf, QSize(1280, 720), &error);
        QCOMPARE(again, first);
        QCOMPARE(QFileInfo(again.constFirst()).lastModified(), written); // não regravou
    }

    // Slides ainda sem arquivo (ex.: projeto de exemplo) não é falha: o input mostra o
    // aviso "nenhum arquivo ainda" no próprio cartão, sem erro no topo da janela.
    void noFileIsNotAnError()
    {
        QString error;
        QVERIFY(SlideDeck::renderPages(QString(), QSize(100, 100), &error).isEmpty());
        QVERIFY2(error.isEmpty(), qPrintable(error));
    }

    void unreadableFileExplainsWhy()
    {
        QString error;
        QVERIFY(SlideDeck::renderPages(folder.filePath(QStringLiteral("x.pdf")), QSize(100, 100), &error).isEmpty());
        QVERIFY(!error.isEmpty());
    }

    // A conversão prepara as páginas fora da interface e mostra quantas faltam.
    void renderReportsEachPage()
    {
        QList<int> done;
        int total = 0;
        SlideDeck::RenderWatch watch;
        watch.progress = [&](int page, int pages) {
            done.append(page);
            total = pages;
        };
        QString error;
        QCOMPARE(SlideDeck::renderPages(makePdf(), QSize(320, 180), &error, watch).size(), 3);
        QCOMPARE(done, (QList<int> {1, 2, 3}));
        QCOMPARE(total, 3);
    }

    void canceledRenderStopsWithoutError()
    {
        const std::atomic_bool canceled {true};
        QString error;
        QVERIFY(SlideDeck::renderPages(makePdf(), QSize(320, 180), &error, {{}, &canceled}).isEmpty());
        QVERIFY2(error.isEmpty(), qPrintable(error));
    }

    // Pasta de imagens gravada pelo programa: só vale com o marcador, e com todas as imagens.
    void pageFolderNeedsTheMarker()
    {
        const QString pages = folder.filePath(QStringLiteral("paginas"));
        SlidePageFolder::reset(pages);
        QVERIFY(saveBlankPage(SlidePageFolder::pagePath(pages, 0)));
        QVERIFY(saveBlankPage(SlidePageFolder::pagePath(pages, 1)));
        QVERIFY(SlidePageFolder::pagePath(pages, 0).endsWith(QStringLiteral("/page-001.png")));
        QCOMPARE(SlidePageFolder::writtenCount(pages), 2);
        QVERIFY(SlidePageFolder::pages(pages).isEmpty()); // pela metade

        QVERIFY(!SlidePageFolder::markComplete(pages, 0));
        QVERIFY(SlidePageFolder::markComplete(pages, 2));
        QCOMPARE(SlidePageFolder::pages(pages),
            (QStringList {SlidePageFolder::pagePath(pages, 0), SlidePageFolder::pagePath(pages, 1)}));

        QFile::remove(SlidePageFolder::pagePath(pages, 1));
        QVERIFY(SlidePageFolder::pages(pages).isEmpty()); // sumiu uma imagem

        SlidePageFolder::reset(pages);
        QVERIFY(QFileInfo(pages).isDir());
        QCOMPARE(SlidePageFolder::writtenCount(pages), 0);
    }

    // Apresentação que o PowerPoint do Windows converteu em imagens: sem PDF, elas são as páginas.
    void presentationConvertedToImagesOpensTheImages()
    {
        const QString presentation = folder.filePath(QStringLiteral("louvor.pptx"));
        QFile original(presentation);
        QVERIFY(original.open(QIODevice::WriteOnly));
        original.write("slides");
        original.close();
        QCOMPARE(SlideDeck::pageCount(presentation), 0); // ainda sem conversão
        QString error;
        QVERIFY(SlideDeck::renderPages(presentation, QSize(1280, 720), &error).isEmpty());
        QVERIFY(error.isEmpty());

        const QString pages = SlideCache::pagesFolderFor(presentation);
        SlidePageFolder::reset(pages);
        for (int index = 0; index < 3; ++index)
            QVERIFY(saveBlankPage(SlidePageFolder::pagePath(pages, index)));
        QVERIFY(SlidePageFolder::markComplete(pages, 3));

        QVERIFY(SlideCache::isReady(presentation));
        QCOMPARE(SlideDeck::pageCount(presentation), 3);
        QCOMPARE(SlideDeck::renderPages(presentation, QSize(1280, 720), &error), SlidePageFolder::pages(pages));
        QVERIFY(error.isEmpty());
    }
};

QTEST_MAIN(TestSlideDeck)
#include "tst_slidedeck.moc"
