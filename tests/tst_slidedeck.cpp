#include "SlideDeck.h"

#include <QElapsedTimer>
#include <QFileInfo>
#include <QImage>
#include <QPainter>
#include <QPdfWriter>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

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
};

QTEST_MAIN(TestSlideDeck)
#include "tst_slidedeck.moc"
