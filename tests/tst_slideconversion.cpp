#include "FakeEngine.h"
#include "InputModel.h"
#include "SlideCache.h"
#include "SlideConversion.h"
#include "SlideConversionController.h"
#include "SlideDeck.h"
#include "SlidePageFolder.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QPainter>
#include <QPdfWriter>
#include <QSemaphore>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include <atomic>

using namespace fourclip;
using fourclip::test::FakeEngine;

namespace {

// Conversor de teste: copia um PDF pronto para o destino (ou grava imagens de slides, como o
// PowerPoint do Windows), ou falha, ou fica preso até ser liberado (para ver o "Convertendo…" e
// cancelar). Conta as chamadas e quantas rodam juntas.
struct FakeConverterState
{
    QString pdf; // PDF que a conversão "gera"
    QString error; // não vazio = falha com este motivo
    bool installed = true;
    bool holds = false; // espera `release` ou o cancelamento
    SlideConverter::Output output = SlideConverter::Output::Pdf;
    int slides = 3; // Output::Images: quantas imagens grava
    bool holdsAfterFirstSlide = false; // Output::Images: espera `release` depois do primeiro slide
    QSize pageSize; // Output::Images: o tamanho que o último Job pediu
    QSemaphore release;
    std::atomic_int calls {0};
    std::atomic_int running {0};
    std::atomic_int mostAtOnce {0};
    std::atomic_bool sawCancel {false};
};

class FakeConverter final : public SlideConverter
{
public:
    FakeConverter(QString name, FakeConverterState *state)
        : m_name(std::move(name))
        , m_state(state)
    { }

    QString name() const override { return m_name; }
    bool canOpen(const QString &) const override { return m_state->installed; }
    Output output() const override { return m_state->output; }

    Result convert(const Job &job) const override
    {
        ++m_state->calls;
        m_state->mostAtOnce = std::max(m_state->mostAtOnce.load(), ++m_state->running);
        const Result result = work(job);
        --m_state->running;
        return result;
    }

private:
    Result work(const Job &job) const
    {
        if (m_state->holds && !waitForRelease(job))
            return canceled();
        if (!m_state->error.isEmpty())
            return {false, m_state->error};
        if (m_state->output == Output::Images)
            return writeSlides(job);
        return {QFile::copy(m_state->pdf, job.pdf), {}};
    }

    Result writeSlides(const Job &job) const
    {
        m_state->pageSize = job.pageSize;
        QImage slide(QSize(160, 90), QImage::Format_RGB32);
        slide.fill(Qt::darkBlue);
        for (int index = 0; index < m_state->slides; ++index) {
            if (!slide.save(SlidePageFolder::pagePath(job.pagesFolder, index), "PNG"))
                return {false, QStringLiteral("não gravou o slide")};
            if (job.progress)
                job.progress(index + 1, m_state->slides);
            if (index == 0 && m_state->holdsAfterFirstSlide && !waitForRelease(job))
                return canceled();
        }
        return {true, {}};
    }

    bool waitForRelease(const Job &job) const
    {
        while (!m_state->release.tryAcquire(1, 10)) {
            if (job.canceled->load()) {
                m_state->sawCancel = true;
                return false;
            }
        }
        return true;
    }

    static Result canceled() { return {false, QStringLiteral("cancelada")}; }

    QString m_name;
    FakeConverterState *m_state;
};

} // namespace

// Apresentações no input de Slides: o que converte, quando, o estado que o formulário vê e o
// que acontece com os inputs quando a conversão termina.
class TestSlideConversion : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir *folder = nullptr;
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    FakeConverterState *first = nullptr;
    FakeConverterState *second = nullptr;
    SlideConversionController *controller = nullptr;
    QSize frame; // quadro do programa que o controlador vê

    // PDF de 3 páginas desenhado pelo teste (só retângulos).
    QString makePdf(const QString &name) const
    {
        const QString path = folder->filePath(name);
        QPdfWriter writer(path);
        QPainter painter(&writer);
        for (int page = 0; page < 3; ++page) {
            if (page > 0)
                writer.newPage();
            painter.fillRect(QRect(100, 100, 2000, 1000), Qt::darkBlue);
        }
        painter.end();
        return path;
    }

    QString presentation(const QString &name, const QByteArray &content = "slides") const
    {
        const QString path = folder->filePath(name);
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly) || file.write(content) != content.size())
            qFatal("não criou %s", qPrintable(path));
        return path;
    }

    static Input slidesInput(InputId id, const QString &file)
    {
        Input input;
        input.id = id;
        input.kind = InputKind::Slides;
        input.name = QStringLiteral("Liturgia");
        input.settings.insert(QStringLiteral("file"), file);
        return input;
    }

    void createController(bool withSecond = false)
    {
        SlideConversionController::Parts parts {engine, inputs, {}, std::chrono::seconds(5), [this] { return frame; }};
        parts.converters.push_back(std::make_unique<FakeConverter>(QStringLiteral("Keynote"), first));
        if (withSecond)
            parts.converters.push_back(std::make_unique<FakeConverter>(QStringLiteral("LibreOffice"), second));
        controller = new SlideConversionController(std::move(parts), this);
    }

private slots:
    void initTestCase() { QStandardPaths::setTestModeEnabled(true); }

    void init()
    {
        QDir(QStandardPaths::writableLocation(QStandardPaths::CacheLocation)).removeRecursively();
        folder = new QTemporaryDir;
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        first = new FakeConverterState;
        first->pdf = makePdf(QStringLiteral("gerado.pdf"));
        second = new FakeConverterState;
        second->pdf = first->pdf;
        frame = QSize(1920, 1080);
    }

    void cleanup()
    {
        first->release.release(100); // nenhuma conversão presa segura o fim do teste
        delete controller; // espera a conversão em curso parar
        controller = nullptr;
        delete inputs;
        delete engine;
        delete first;
        delete second;
        delete folder;
    }

    void acceptsPdfAndPresentations_data()
    {
        QTest::addColumn<QString>("file");
        QTest::addColumn<bool>("accepted");
        QTest::newRow("pdf") << "a.pdf" << true;
        QTest::newRow("pptx") << "a.PPTX" << true;
        QTest::newRow("ppt") << "a.ppt" << true;
        QTest::newRow("keynote") << "a.key" << true;
        QTest::newRow("impress") << "a.odp" << true;
        QTest::newRow("texto") << "a.txt" << false;
        QTest::newRow("word") << "a.docx" << false;
    }

    void acceptsPdfAndPresentations()
    {
        QFETCH(QString, file);
        QFETCH(bool, accepted);
        createController();
        QCOMPARE(controller->accepts(file), accepted);
        QCOMPARE(controller->filePatterns(), QStringLiteral("*.pdf *.pptx *.ppt *.key *.odp"));
    }

    void pdfOpensWithoutConverting()
    {
        createController();
        controller->watch(makePdf(QStringLiteral("culto.pdf")));
        QVERIFY(!controller->converting());
        QCOMPARE(controller->pages(), 3);
        QCOMPARE(first->calls.load(), 0);
    }

    // "Convertendo com o Keynote…" enquanto roda; depois, as páginas do PDF convertido.
    void presentationShowsConvertingThenPages()
    {
        first->holds = true;
        createController();
        QSignalSpy changed(controller, &SlideConversionController::changed);
        controller->watch(presentation(QStringLiteral("liturgia.pptx")));
        QVERIFY(controller->converting());
        QCOMPARE(controller->pages(), 0);
        QTRY_COMPARE(controller->program(), QStringLiteral("Keynote"));

        first->release.release();
        QTRY_VERIFY(!controller->converting());
        QCOMPARE(controller->pages(), 3);
        QVERIFY(controller->error().isEmpty());
        QVERIFY(controller->program().isEmpty());
        QVERIFY(changed.count() >= 3); // começou, programa, terminou
    }

    void convertedPdfIsReusedFromTheCache()
    {
        createController();
        const QString file = presentation(QStringLiteral("liturgia.pptx"));
        controller->watch(file);
        QTRY_VERIFY(!controller->converting());
        controller->watch(file);
        QVERIFY(!controller->converting());
        QCOMPARE(first->calls.load(), 1);
        QVERIFY(SlideCache::isReady(file));
        QVERIFY(QFileInfo(SlideCache::pdfFor(file)).size() > 0);
    }

    void changedOriginalIsConvertedAgain()
    {
        createController();
        const QString file = presentation(QStringLiteral("liturgia.pptx"));
        controller->watch(file);
        QTRY_VERIFY(!controller->converting());
        const QString oldPdf = SlideCache::pdfFor(file);

        presentation(QStringLiteral("liturgia.pptx"), "slides editados");
        QFile edited(file);
        QVERIFY(edited.open(QIODevice::ReadWrite));
        QVERIFY(edited.setFileTime(QDateTime::currentDateTime().addSecs(60), QFileDevice::FileModificationTime));
        edited.close();

        QVERIFY(SlideCache::pdfFor(file) != oldPdf);
        QVERIFY(!SlideCache::isReady(file));
        controller->watch(file);
        QVERIFY(controller->converting());
        QTRY_VERIFY(!controller->converting());
        QCOMPARE(first->calls.load(), 2);
        QCOMPARE(controller->pages(), 3);
    }

    // A fonte estava vazia até a conversão; ao terminar, cada input com o arquivo é recriado.
    void projectInputsAreConvertedAndRefreshed()
    {
        createController();
        const QString file = presentation(QStringLiteral("liturgia.pptx"));
        inputs->setInputs(
            {slidesInput(1, file), slidesInput(2, file), slidesInput(3, makePdf(QStringLiteral("b.pdf")))});
        QTRY_COMPARE(engine->updatedInputs, (QList<InputId> {1, 2}));
        QCOMPARE(first->calls.load(), 1);
    }

    void addedInputIsConverted()
    {
        createController();
        inputs->append(slidesInput(4, presentation(QStringLiteral("avisos.key"))));
        QTRY_COMPARE(engine->updatedInputs, (QList<InputId> {4}));
    }

    // Uma conversão por vez: o Keynote não abre duas exportações juntas.
    void conversionsRunOneAtATime()
    {
        createController();
        inputs->setInputs({slidesInput(1, presentation(QStringLiteral("a.pptx"))),
            slidesInput(2, presentation(QStringLiteral("b.pptx"))),
            slidesInput(3, presentation(QStringLiteral("c.pptx")))});
        QTRY_COMPARE(engine->updatedInputs.size(), 3);
        QCOMPARE(first->mostAtOnce.load(), 1);
    }

    void noConverterExplainsWhatToDo()
    {
        first->installed = false;
        createController();
        controller->watch(presentation(QStringLiteral("liturgia.pptx")));
        QTRY_VERIFY(!controller->converting());
        QVERIFY2(controller->error().contains(QStringLiteral("LibreOffice")), qPrintable(controller->error()));
        QVERIFY(controller->error().contains(QStringLiteral("PDF")));
        QVERIFY(controller->error().contains(QStringLiteral("liturgia.pptx")));
        QCOMPARE(controller->pages(), 0);
    }

    void nextConverterIsTriedWhenOneFails()
    {
        first->error = QStringLiteral("sem permissão");
        createController(true);
        controller->watch(presentation(QStringLiteral("liturgia.pptx")));
        QTRY_VERIFY(!controller->converting());
        QVERIFY(controller->error().isEmpty());
        QCOMPARE(second->calls.load(), 1);
        QCOMPARE(controller->pages(), 3);
    }

    void everyFailureIsReported()
    {
        first->error = QStringLiteral("sem permissão");
        second->error = QStringLiteral("arquivo corrompido");
        createController(true);
        controller->watch(presentation(QStringLiteral("liturgia.pptx")));
        QTRY_VERIFY(!controller->converting());
        QVERIFY2(
            controller->error().contains(QStringLiteral("Keynote: sem permissão")), qPrintable(controller->error()));
        QVERIFY(controller->error().contains(QStringLiteral("LibreOffice: arquivo corrompido")));
    }

    // Falha guardada não volta a rodar a cada mudança no projeto; "Tentar de novo" roda.
    void failureWaitsForRetry()
    {
        first->error = QStringLiteral("sem permissão");
        createController();
        const QString file = presentation(QStringLiteral("liturgia.pptx"));
        controller->watch(file);
        QTRY_VERIFY(!controller->error().isEmpty());
        inputs->append(slidesInput(1, file));
        controller->watch(file);
        QCOMPARE(first->calls.load(), 1);

        first->error.clear();
        controller->retry();
        QTRY_VERIFY(!controller->converting());
        QCOMPARE(first->calls.load(), 2);
        QVERIFY(controller->error().isEmpty());
        QCOMPARE(engine->updatedInputs, QList<InputId> {1});
    }

    void cancelStopsWithoutError()
    {
        first->holds = true;
        createController();
        const QString file = presentation(QStringLiteral("liturgia.pptx"));
        controller->watch(file);
        QTRY_COMPARE(first->calls.load(), 1);
        controller->cancel();
        QTRY_VERIFY(!controller->converting());
        QVERIFY(first->sawCancel.load());
        QVERIFY(controller->error().isEmpty());
        QVERIFY(!SlideCache::isReady(file));
        QVERIFY(!QFileInfo::exists(SlideCache::pdfFor(file) + QStringLiteral(".part.pdf")));
    }

    // PDF provisório vazio (programa saiu "bem" sem gravar) não vale como pronto.
    void emptyOutputIsAFailure()
    {
        first->pdf = presentation(QStringLiteral("vazio.pdf"), {});
        createController();
        const QString file = presentation(QStringLiteral("liturgia.pptx"));
        controller->watch(file);
        QTRY_VERIFY(!controller->converting());
        QVERIFY(!controller->error().isEmpty());
        QVERIFY(!SlideCache::isReady(file));
    }

    void convertedIsAnnounced()
    {
        createController();
        QSignalSpy converted(controller, &SlideConversionController::converted);
        const QString file = presentation(QStringLiteral("liturgia.pptx"));
        controller->watch(file);
        QTRY_COMPARE(converted.count(), 1);
        QCOMPARE(converted.constFirst().constFirst().toString(), file);
    }

    // As páginas do PDF convertido viram imagens na thread da conversão, antes de a fonte ser
    // recriada (senão o motor as desenharia na thread da interface): o andamento conta as páginas.
    void convertedPdfPagesArePreparedBeforeRefresh()
    {
        first->holds = true;
        createController();
        const QString file = presentation(QStringLiteral("liturgia.pptx"));
        inputs->setInputs({slidesInput(1, file)});
        controller->watch(file);
        int mostPages = 0;
        QObject scope;
        connect(controller, &SlideConversionController::changed, &scope,
            [&] { mostPages = std::max(mostPages, controller->slidesTotal()); });

        first->release.release();
        QTRY_COMPARE(engine->updatedInputs, QList<InputId> {1});
        QCOMPARE(mostPages, 3);
    }

    // PowerPoint do Windows: grava as imagens dos slides direto, sem PDF, avisando slide a slide.
    void imagesConverterShowsEachSlide()
    {
        first->output = SlideConverter::Output::Images;
        first->holdsAfterFirstSlide = true;
        createController();
        const QString file = presentation(QStringLiteral("louvor.pptx"));
        controller->watch(file);
        QTRY_COMPARE(controller->slidesDone(), 1);
        QCOMPARE(controller->slidesTotal(), 3);
        QVERIFY(controller->converting());
        QVERIFY(!SlideCache::isReady(file)); // pela metade não vale

        first->release.release();
        QTRY_VERIFY(!controller->converting());
        QCOMPARE(controller->pages(), 3);
        QCOMPARE(controller->slidesTotal(), 0);
        QVERIFY(SlideCache::isReady(file));
        QVERIFY(!QFileInfo::exists(SlideCache::pdfFor(file)));
        QString error;
        QCOMPARE(SlideDeck::renderPages(file, QSize(1280, 720), &error),
            SlidePageFolder::pages(SlideCache::pagesFolderFor(file)));
        QVERIFY(error.isEmpty());
    }

    void imagesConvertedAreRefreshedInTheProject()
    {
        first->output = SlideConverter::Output::Images;
        createController();
        inputs->append(slidesInput(4, presentation(QStringLiteral("avisos.pptx"))));
        QTRY_COMPARE(engine->updatedInputs, (QList<InputId> {4}));
    }

    // As imagens não são refeitas quando o quadro muda: saem pelo menos em Full HD.
    void imagesAreAskedAtLeastInFullHd_data()
    {
        QTest::addColumn<QSize>("programFrame");
        QTest::addColumn<QSize>("asked");
        QTest::newRow("720p") << QSize(1280, 720) << QSize(1920, 1080);
        QTest::newRow("1080p") << QSize(1920, 1080) << QSize(1920, 1080);
        QTest::newRow("4K") << QSize(3840, 2160) << QSize(3840, 2160);
    }

    void imagesAreAskedAtLeastInFullHd()
    {
        QFETCH(QSize, programFrame);
        QFETCH(QSize, asked);
        first->output = SlideConverter::Output::Images;
        frame = programFrame;
        createController();
        controller->watch(presentation(QStringLiteral("avisos.pptx")));
        QTRY_VERIFY(!controller->converting());
        QCOMPARE(first->pageSize, asked);
    }

    void imagesWithoutAnySlideAreAFailure()
    {
        first->output = SlideConverter::Output::Images;
        first->slides = 0;
        createController();
        const QString file = presentation(QStringLiteral("vazio.pptx"));
        controller->watch(file);
        QTRY_VERIFY(!controller->converting());
        QVERIFY2(controller->error().contains(QStringLiteral("nenhum slide")), qPrintable(controller->error()));
        QVERIFY(!SlideCache::isReady(file));
    }

    void canceledImagesLeaveNothingBehind()
    {
        first->output = SlideConverter::Output::Images;
        first->holdsAfterFirstSlide = true;
        createController();
        const QString file = presentation(QStringLiteral("louvor.pptx"));
        controller->watch(file);
        QTRY_COMPARE(controller->slidesDone(), 1);
        controller->cancel();
        QTRY_VERIFY(!controller->converting());
        QVERIFY(first->sawCancel.load());
        QVERIFY(controller->error().isEmpty());
        QVERIFY(!SlideCache::isReady(file));
        QVERIFY(!QFileInfo::exists(SlideCache::pagesFolderFor(file)));
    }
};

QTEST_MAIN(TestSlideConversion)
#include "tst_slideconversion.moc"
