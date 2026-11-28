#include "DemoProject.h"
#include "DroppedFiles.h"
#include "FakeEngine.h"
#include "FileDropController.h"
#include "InputDraft.h"
#include "InputModel.h"
#include "InputsController.h"
#include "OverlayController.h"
#include "SwitcherController.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;
using fourclip::test::FakeEngine;

// Arquivos arrastados do Finder para a grade: o tipo pela extensão (DroppedFiles) e os inputs
// criados com os padrões do "Adicionar input" (FileDropController).
class TestFileDrop : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir *folder = nullptr;
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    InputsController *library = nullptr;
    FileDropController *drop = nullptr;

    QString touch(const QString &relative) const
    {
        const QString path = folder->filePath(relative);
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly))
            qFatal("não criou %s", qPrintable(path));
        return QFileInfo(path).absoluteFilePath();
    }

    static QList<QUrl> urls(const QStringList &paths)
    {
        QList<QUrl> result;
        for (const QString &path : paths)
            result.append(QUrl::fromLocalFile(path));
        return result;
    }

    const Input &input(int id) const { return *inputs->find(id); }

private slots:
    void init()
    {
        folder = new QTemporaryDir;
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        inputs->setInputs(makeDemoProject().inputs);
        switcher = new SwitcherController(engine, inputs, new TransitionsController(this), this);
        overlays = new OverlayController(engine, inputs, this);
        library = new InputsController(engine, inputs, switcher, overlays, this);
        drop = new FileDropController(library, this);
    }

    void cleanup()
    {
        delete drop;
        delete library;
        delete overlays;
        delete switcher;
        delete inputs;
        delete engine;
        delete folder;
    }

    void kindComesFromTheExtension_data()
    {
        QTest::addColumn<QString>("file");
        QTest::addColumn<int>("kind");
        QTest::newRow("vídeo") << "abertura.MP4" << int(InputKind::Video);
        QTest::newRow("áudio") << "hino.mp3" << int(InputKind::Video);
        QTest::newRow("imagem") << "logo.png" << int(InputKind::Image);
        QTest::newRow("pdf") << "louvor.pdf" << int(InputKind::Slides);
        QTest::newRow("powerpoint") << "liturgia.PPTX" << int(InputKind::Slides);
        QTest::newRow("powerpoint antigo") << "avisos.ppt" << int(InputKind::Slides);
        QTest::newRow("keynote") << "sermao.key" << int(InputKind::Slides);
        QTest::newRow("impress") << "letras.odp" << int(InputKind::Slides);
    }

    void kindComesFromTheExtension()
    {
        QFETCH(QString, file);
        QFETCH(int, kind);
        InputKind::Value found;
        QVERIFY(DroppedFiles::kindOf(file, &found));
        QCOMPARE(int(found), kind);
    }

    void unsupportedFilesAndMissingPathsAreSkipped()
    {
        const DroppedFiles files = DroppedFiles::fromPaths(
            {touch(QStringLiteral("notas.txt")), touch(QStringLiteral("logo.png")), folder->filePath(QStringLiteral("sumiu.mp4"))});
        QCOMPARE(files.accepted.size(), 1);
        QCOMPARE(files.skipped, (QStringList{QStringLiteral("notas.txt"), QStringLiteral("sumiu.mp4")}));
    }

    // Pasta: só os aceitos de dentro, em ordem de nome com números ("2" antes de "10"), sem
    // subpastas; pasta sem nada aceito fica de fora pelo nome.
    void folderAddsItsAcceptedFilesInNaturalOrder()
    {
        touch(QStringLiteral("culto/10.jpg"));
        touch(QStringLiteral("culto/2.jpg"));
        touch(QStringLiteral("culto/leia-me.txt"));
        touch(QStringLiteral("culto/extras/fundo.mp4"));
        touch(QStringLiteral("vazia/notas.txt"));
        const DroppedFiles files =
            DroppedFiles::fromPaths({folder->filePath(QStringLiteral("culto")), folder->filePath(QStringLiteral("vazia"))});
        QCOMPARE(files.accepted.size(), 2);
        QCOMPARE(QFileInfo(files.accepted.at(0).path).fileName(), QStringLiteral("2.jpg"));
        QCOMPARE(QFileInfo(files.accepted.at(1).path).fileName(), QStringLiteral("10.jpg"));
        QCOMPARE(files.skipped, QStringList{QStringLiteral("vazia")});
    }

    // Um input por arquivo, na ordem do arraste, com o nome do arquivo, o arquivo nas configurações
    // e a aba aberta.
    void addFilesCreatesOneInputPerFileInOrder()
    {
        const int before = inputs->rowCount();
        const QList<int> ids = drop->addFiles(
            urls({touch(QStringLiteral("Abertura.mov")), touch(QStringLiteral("logo.png")), touch(QStringLiteral("Louvor.pdf"))}),
            QStringLiteral("louvor"));
        QCOMPARE(ids.size(), 3);
        QCOMPARE(inputs->rowCount(), before + 3);
        QCOMPARE(input(ids.at(0)).kind, InputKind::Video);
        QCOMPARE(input(ids.at(1)).kind, InputKind::Image);
        QCOMPARE(input(ids.at(2)).kind, InputKind::Slides);
        QCOMPARE(input(ids.at(0)).name, QStringLiteral("Abertura"));
        QCOMPARE(input(ids.at(0)).settings.value(QStringLiteral("file")).toString(), folder->filePath(QStringLiteral("Abertura.mov")));
        QCOMPARE(input(ids.at(0)).detail, QStringLiteral("Vídeo · Abertura.mov"));
        QCOMPARE(input(ids.at(2)).groups, QStringList{QStringLiteral("louvor")});
        QCOMPARE(inputs->inputs().last().id, ids.at(2));
    }

    // Fora de uma aba do operador, os inputs entram sem aba (como no diálogo).
    void noGroupLeavesTheInputsWithoutTabs()
    {
        const QList<int> ids = drop->addFiles(urls({touch(QStringLiteral("hino.wav"))}), QString());
        QCOMPARE(ids.size(), 1);
        QVERIFY(input(ids.first()).groups.isEmpty());
    }

    // Os mesmos padrões do "Adicionar input" (newDraft): repetir desligado, câmera não entra aqui.
    void inputsStartWithTheDialogDefaults()
    {
        const QList<int> ids = drop->addFiles(urls({touch(QStringLiteral("fundo.mp4"))}), QString());
        QVERIFY(!input(ids.first()).settings.value(QStringLiteral("loop")).toBool());
        QCOMPARE(input(ids.first()).audio.toMap(), InputDraft::toInput(library->newDraft(int(InputKind::Video)), 0).audio.toMap());
    }

    void skippedFilesAreAnnouncedByName()
    {
        QSignalSpy notice(drop, &FileDropController::notice);
        const QList<int> ids = drop->addFiles(
            urls({touch(QStringLiteral("notas.txt")), touch(QStringLiteral("logo.png"))})
                << QUrl(QStringLiteral("https://exemplo.com/video")),
            QString());
        QCOMPARE(ids.size(), 1);
        QCOMPARE(notice.size(), 1);
        const QString message = notice.first().first().toString();
        QVERIFY(message.contains(QStringLiteral("notas.txt")));
        QVERIFY(message.contains(QStringLiteral("https://exemplo.com/video")));
    }

    void nothingSkippedMeansNoNotice()
    {
        QSignalSpy notice(drop, &FileDropController::notice);
        drop->addFiles(urls({touch(QStringLiteral("logo.png"))}), QString());
        QCOMPARE(notice.size(), 0);
    }

    void previewCountsWithoutAddingAnything()
    {
        const int before = inputs->rowCount();
        const QVariantMap counts = drop->preview(
            urls({touch(QStringLiteral("a.png")), touch(QStringLiteral("b.mp4")), touch(QStringLiteral("c.docx"))}));
        QCOMPARE(counts.value(QStringLiteral("accepted")).toInt(), 2);
        QCOMPARE(counts.value(QStringLiteral("skipped")).toInt(), 1);
        QCOMPARE(inputs->rowCount(), before);
    }
};

QTEST_GUILESS_MAIN(TestFileDrop)
#include "tst_filedrop.moc"
