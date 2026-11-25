#include "MediaCopier.h"
#include "MediaPackController.h"
#include "MediaPackJob.h"
#include "MediaPackPlan.h"
#include "PresetFiles.h"
#include "PresetsController.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace fourclip;

namespace {

Input fileInput(InputId id, const QString &file)
{
    Input input;
    input.id = id;
    input.name = QStringLiteral("Input %1").arg(id);
    input.kind = InputKind::Video;
    input.settings = {{QStringLiteral("file"), file}};
    return input;
}

QString fileOf(const Input &input)
{
    return input.settings.value(QStringLiteral("file")).toString();
}

} // namespace

// Empacotar mídias: plano (nomes, já empacotado), cópia segura, job em thread e controlador.
class TestMediaPack : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<QTemporaryDir> dir;
    std::unique_ptr<QSettings> settings;
    std::unique_ptr<PresetsController> presets;
    std::unique_ptr<MediaPackController> pack;
    Project current;
    qint64 freeBytes = 0;

    QString touch(const QString &relative, const QByteArray &bytes = QByteArrayLiteral("conteúdo"))
    {
        const QString path = dir->filePath(relative);
        QDir().mkpath(QFileInfo(path).absolutePath());
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly))
            return {};
        file.write(bytes);
        return path;
    }
    QString preset() const { return dir->filePath(QStringLiteral("Presets/Evento.4clip")); }
    QString packed(const QString &name) const { return dir->filePath(QStringLiteral("Presets/Evento - mídias/") + name); }

    static void setModified(const QString &path, const QDateTime &when)
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::ReadWrite));
        QVERIFY(file.setFileTime(when, QFileDevice::FileModificationTime));
    }

    static QByteArray read(const QString &path)
    {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }

    void makeControllers()
    {
        PresetsController::Hooks hooks{[this] { return current; },
                                       [this](const Project &project) { current = project; },
                                       [this](const QString &name, const QString &) { current.name = name; },
                                       {}};
        presets = std::make_unique<PresetsController>(PresetHistory(settings.get()), hooks);
        pack = std::make_unique<MediaPackController>(
            MediaPackController::Parts{presets.get(), [this] { return current; }, [this](const QString &) {
                                           return freeBytes;
                                       }});
    }

    bool packAndWait()
    {
        QSignalSpy finished(pack.get(), &MediaPackController::finished);
        if (!pack->saveAs(preset(), QStringLiteral("Evento"), {}, PresetParts{}.names()))
            return false;
        return finished.wait(5000) && finished.first().first().toBool();
    }

private slots:
    void init()
    {
        dir = std::make_unique<QTemporaryDir>();
        settings = std::make_unique<QSettings>(dir->filePath(QStringLiteral("settings.ini")), QSettings::IniFormat);
        current = Project{};
        current.name = QStringLiteral("Evento");
        freeBytes = qint64(1) << 40;
        makeControllers();
    }

    void cleanup()
    {
        pack.reset();
        presets.reset();
        settings.reset();
        dir.reset();
    }

    void planNamesCollisionsAndSkipsMissing()
    {
        const QString a = touch(QStringLiteral("um/abertura.mp4"));
        const QString b = touch(QStringLiteral("dois/abertura.mp4"));
        const QList<Input> inputs{fileInput(1, a), fileInput(2, b), fileInput(3, a),
                                  fileInput(4, dir->filePath(QStringLiteral("sumiu.mp4")))};

        const MediaPackPlan plan = MediaPackPlan::make(inputs, preset());
        QCOMPARE(plan.folder, dir->filePath(QStringLiteral("Presets/Evento - mídias")));
        QCOMPARE(plan.files.size(), 2);
        QCOMPARE(plan.files.at(0).target, packed(QStringLiteral("abertura.mp4")));
        QCOMPARE(plan.files.at(1).target, packed(QStringLiteral("abertura (2).mp4")));
        QCOMPARE(plan.missing, QStringList{dir->filePath(QStringLiteral("sumiu.mp4"))});
        QCOMPARE(plan.totalBytes(), 2 * QFileInfo(a).size());
    }

    void planKeepsAlreadyPackedFilesAndTheirNames()
    {
        const QString inside = touch(QStringLiteral("Presets/Evento - mídias/abertura.mp4"));
        const QString outside = touch(QStringLiteral("fora/abertura.mp4"));
        const MediaPackPlan plan = MediaPackPlan::make({fileInput(1, outside), fileInput(2, inside)}, preset());
        QCOMPARE(plan.files.at(0).target, packed(QStringLiteral("abertura (2).mp4")));
        QCOMPARE(plan.files.at(1).target, inside);
        QVERIFY(plan.files.at(1).isUpToDate());
        QCOMPARE(plan.bytesToCopy(), QFileInfo(outside).size());
    }

    void copierCopiesWithTheOriginalDateAndSkipsUpToDate()
    {
        const QString source = touch(QStringLiteral("fora/a.mp4"), QByteArray(1000, 'v'));
        const MediaPackPlan plan = MediaPackPlan::make({fileInput(1, source)}, preset());
        QString error;
        QCOMPARE(MediaCopier::copy(plan, [](qint64, qint64) { return true; }, &error), MediaCopier::Result::Done);
        QCOMPARE(read(packed(QStringLiteral("a.mp4"))), QByteArray(1000, 'v'));
        QVERIFY(!QFileInfo::exists(packed(QStringLiteral("a.mp4.part"))));
        QVERIFY(plan.files.first().isUpToDate());

        int calls = 0;
        QCOMPARE(MediaCopier::copy(plan, [&calls](qint64, qint64) { return ++calls > 0; }, &error),
                 MediaCopier::Result::Done);
        QCOMPARE(calls, 0); // já estava lá: nada copiado de novo
        QCOMPARE(MediaPackPlan::make({fileInput(1, source)}, preset()).bytesToCopy(), 0);
    }

    // Um arquivo diferente que já está na pasta (posto à mão, de outro preset com o mesmo nome,
    // de um original que mudou) nunca é sobrescrito: a cópia ganha o próximo sufixo livre.
    void planNeverOverwritesAnotherFileInTheFolder()
    {
        const QString logo = touch(QStringLiteral("fora/logo.png"), QByteArrayLiteral("novo"));
        const QString first = touch(QStringLiteral("um/abertura.mp4"), QByteArrayLiteral("um"));
        const QString second = touch(QStringLiteral("dois/abertura.mp4"), QByteArrayLiteral("dois"));
        touch(QStringLiteral("Presets/Evento - mídias/logo.png"), QByteArrayLiteral("ÚNICA CÓPIA DO LOGO ANTIGO"));
        touch(QStringLiteral("Presets/Evento - mídias/abertura (2).mp4"), QByteArrayLiteral("outro"));
        const MediaPackPlan plan =
            MediaPackPlan::make({fileInput(1, logo), fileInput(2, first), fileInput(3, second)}, preset());
        QCOMPARE(plan.files.at(0).target, packed(QStringLiteral("logo (2).png")));
        QCOMPARE(plan.files.at(1).target, packed(QStringLiteral("abertura.mp4")));
        QCOMPARE(plan.files.at(2).target, packed(QStringLiteral("abertura (3).mp4")));

        QString error;
        QCOMPARE(MediaCopier::copy(plan, [](qint64, qint64) { return true; }, &error), MediaCopier::Result::Done);
        QCOMPARE(read(packed(QStringLiteral("logo.png"))), QByteArrayLiteral("ÚNICA CÓPIA DO LOGO ANTIGO"));
        QCOMPARE(read(packed(QStringLiteral("abertura (2).mp4"))), QByteArrayLiteral("outro"));
        QCOMPARE(read(packed(QStringLiteral("logo (2).png"))), QByteArrayLiteral("novo"));
    }

    // A cópia em dia do mesmo original continua com o nome dela (não ganha sufixo).
    void planReusesTheUpToDateCopy()
    {
        const QString source = touch(QStringLiteral("fora/a.mp4"));
        QString error;
        QCOMPARE(MediaCopier::copy(MediaPackPlan::make({fileInput(1, source)}, preset()),
                                   [](qint64, qint64) { return true; }, &error),
                 MediaCopier::Result::Done);
        const MediaPackPlan again = MediaPackPlan::make({fileInput(1, source)}, preset());
        QCOMPARE(again.files.first().target, packed(QStringLiteral("a.mp4")));
        QCOMPARE(again.bytesToCopy(), 0);
    }

    // Pequeno (cabe no buffer do QFile) e com o último pedaço pequeno: a data do original vale
    // nos dois. O original é de dias atrás, para a data de "agora" não passar por ela.
    void copierKeepsTheOriginalDate_data()
    {
        QTest::addColumn<qint64>("bytes");
        QTest::newRow("pequeno") << qint64(1000);
        QTest::newRow("último pedaço pequeno") << qint64(MediaCopier::ChunkBytes + 1000);
    }
    void copierKeepsTheOriginalDate()
    {
        QFETCH(qint64, bytes);
        const QString source = touch(QStringLiteral("fora/a.mp4"), QByteArray(bytes, 'v'));
        const QDateTime old = QDateTime::currentDateTime().addDays(-3);
        setModified(source, old);
        const MediaPackPlan plan = MediaPackPlan::make({fileInput(1, source)}, preset());
        QString error;
        QCOMPARE(MediaCopier::copy(plan, [](qint64, qint64) { return true; }, &error), MediaCopier::Result::Done);
        QCOMPARE(QFileInfo(packed(QStringLiteral("a.mp4"))).lastModified().toSecsSinceEpoch(), old.toSecsSinceEpoch());
        QCOMPARE(MediaPackPlan::make({fileInput(1, source)}, preset()).bytesToCopy(), 0);
    }

    // FAT32 (pendrive) guarda a data em passos de 2 s: a cópia de um original com segundo
    // ímpar fica 1 s antes e continua valendo.
    void copyOnFatWithRoundedDateIsUpToDate()
    {
        const QDateTime odd = QDateTime::fromSecsSinceEpoch(1'700'000'001);
        const QString source = touch(QStringLiteral("fora/a.mp4"));
        const QString copy = touch(QStringLiteral("Presets/Evento - mídias/a.mp4"));
        setModified(source, odd);
        setModified(copy, odd.addSecs(-1));
        QVERIFY((PackedFile{source, copy, QFileInfo(source).size()}.isUpToDate()));
        setModified(copy, odd.addSecs(-3));
        QVERIFY(!(PackedFile{source, copy, QFileInfo(source).size()}.isUpToDate()));
    }

    void cancellingLeavesNoPartialFile()
    {
        const QString source = touch(QStringLiteral("fora/grande.mp4"), QByteArray(MediaCopier::ChunkBytes * 3, 'g'));
        const MediaPackPlan plan = MediaPackPlan::make({fileInput(1, source)}, preset());
        QString error;
        QCOMPARE(MediaCopier::copy(plan, [](qint64 copied, qint64) { return copied < MediaCopier::ChunkBytes; }, &error),
                 MediaCopier::Result::Cancelled);
        QVERIFY(!QFileInfo::exists(packed(QStringLiteral("grande.mp4"))));
        QVERIFY(!QFileInfo::exists(packed(QStringLiteral("grande.mp4.part"))));
    }

    void jobRunsInAnotherThreadAndReportsProgress()
    {
        const QString source = touch(QStringLiteral("fora/a.mp4"), QByteArray(MediaCopier::ChunkBytes + 10, 'a'));
        MediaPackJob job(MediaPackPlan::make({fileInput(1, source)}, preset()));
        QSignalSpy progressed(&job, &MediaPackJob::progressed);
        auto result = MediaCopier::Result::Failed;
        bool done = false;
        connect(&job, &MediaPackJob::finished, this, [&](MediaCopier::Result value, const QString &) {
            result = value;
            done = true;
        });
        job.start();
        QTRY_VERIFY_WITH_TIMEOUT(done, 5000);
        QCOMPARE(result, MediaCopier::Result::Done);
        QVERIFY(progressed.size() >= 2);
        QCOMPARE(progressed.last().at(0).toLongLong(), progressed.last().at(1).toLongLong());
    }

    void infoCountsFilesSizeAndSpace()
    {
        current.inputs = {fileInput(1, touch(QStringLiteral("a.mp4"))), fileInput(2, dir->filePath(QStringLiteral("x.png")))};
        freeBytes = 5;
        const QVariantMap info = pack->info(preset());
        QCOMPARE(info.value(QStringLiteral("files")).toInt(), 1);
        QCOMPARE(info.value(QStringLiteral("missing")).toInt(), 1);
        QCOMPARE(info.value(QStringLiteral("enoughSpace")).toBool(), false);
        QCOMPARE(info.value(QStringLiteral("folderName")).toString(), QStringLiteral("Evento - mídias"));
    }

    void notEnoughSpaceIsRefusedBeforeCopying()
    {
        current.inputs = {fileInput(1, touch(QStringLiteral("fora/a.mp4"), QByteArray(100, 'a')))};
        freeBytes = 10;
        QSignalSpy failed(pack.get(), &MediaPackController::failed);
        QVERIFY(!pack->saveAs(preset(), QStringLiteral("Evento"), {}, PresetParts{}.names()));
        QCOMPARE(failed.size(), 1);
        QVERIFY(!pack->busy());
        QVERIFY(!QFileInfo::exists(preset()));
        QVERIFY(!QFileInfo::exists(packed(QStringLiteral("a.mp4"))));
    }

    void packingWritesTheFourclipAtTheEndWithRelativePaths()
    {
        const QString source = touch(QStringLiteral("fora/abertura.mp4"));
        current.inputs = {fileInput(1, source)};
        QSignalSpy busy(pack.get(), &MediaPackController::busyChanged);
        QVERIFY(packAndWait());
        QCOMPARE(busy.size(), 2);
        QVERIFY(!pack->busy());
        QCOMPARE(pack->progress(), 1.0);

        QVERIFY(read(preset()).contains("\"file\": \"Evento - mídias/abertura.mp4\""));
        Project loaded;
        QString error;
        QVERIFY(PresetFiles::load(preset(), &loaded, &error));
        QCOMPARE(fileOf(loaded.inputs.first()), packed(QStringLiteral("abertura.mp4")));
        QCOMPARE(fileOf(current.inputs.first()), source); // o projeto aberto segue usando o original
    }

    void laterSavesKeepPackedPathsWithoutCopying()
    {
        current.inputs = {fileInput(1, touch(QStringLiteral("fora/abertura.mp4")))};
        QVERIFY(packAndWait());
        QFile::remove(packed(QStringLiteral("abertura.mp4"))); // se copiasse de novo, voltaria

        QVERIFY(presets->save()); // o mesmo caminho do salvamento automático
        QVERIFY(read(preset()).contains("\"file\": \"Evento - mídias/abertura.mp4\""));
        QVERIFY(!QFileInfo::exists(packed(QStringLiteral("abertura.mp4"))));
    }

    // "Salvar como" comum para outro arquivo grava os originais, não as cópias do pendrive.
    void saveAsElsewhereWritesTheOriginalPaths()
    {
        const QString source = touch(QStringLiteral("fora/abertura.mp4"));
        current.inputs = {fileInput(1, source)};
        QVERIFY(packAndWait());
        const QString other = dir->filePath(QStringLiteral("Documentos/Outro.4clip"));
        QVERIFY(presets->saveAs(other, QStringLiteral("Outro"), {}));
        QVERIFY(!read(other).contains("Evento - mídias"));
        Project loaded;
        QString error;
        QVERIFY(PresetFiles::load(other, &loaded, &error));
        QCOMPARE(fileOf(loaded.inputs.first()), source);
        QVERIFY(presets->save()); // o automático, agora no Outro.4clip
        QVERIFY(!read(other).contains("Evento - mídias"));
    }

    void openingAnotherPresetForgetsPackedPaths()
    {
        const QString source = touch(QStringLiteral("fora/abertura.mp4"));
        current.inputs = {fileInput(1, source)};
        QVERIFY(packAndWait());
        QVERIFY(presets->openPreset(preset()));

        current.inputs = {fileInput(1, source)}; // o projeto voltou a usar o original
        QVERIFY(presets->save());
        QVERIFY(!read(preset()).contains("Evento - mídias"));
    }

    void cancellingKeepsTheFourclipUntouched()
    {
        current.inputs = {fileInput(1, touch(QStringLiteral("fora/grande.mp4"), QByteArray(MediaCopier::ChunkBytes * 8, 'g')))};
        QSignalSpy finished(pack.get(), &MediaPackController::finished);
        QVERIFY(pack->saveAs(preset(), QStringLiteral("Evento"), {}, {QStringLiteral("outputs")}));
        pack->cancel();
        QVERIFY(finished.wait(5000));
        QCOMPARE(finished.first().first().toBool(), false);
        QCOMPARE(presets->parts(), PresetParts{}.names()); // cancelar não troca as partes
        QVERIFY(!QFileInfo::exists(preset()));
        QVERIFY(!QFileInfo::exists(packed(QStringLiteral("grande.mp4"))));
        QVERIFY(!QFileInfo::exists(packed(QStringLiteral("grande.mp4.part"))));
    }

    void secondPackWhileBusyIsRefused()
    {
        current.inputs = {fileInput(1, touch(QStringLiteral("fora/grande.mp4"), QByteArray(MediaCopier::ChunkBytes * 4, 'g')))};
        QSignalSpy finished(pack.get(), &MediaPackController::finished);
        QVERIFY(pack->saveAs(preset(), QStringLiteral("Evento"), {}, PresetParts{}.names()));
        QVERIFY(!pack->saveAs(preset(), QStringLiteral("Evento"), {}, PresetParts{}.names()));
        QVERIFY(finished.wait(5000));
    }
};

QTEST_GUILESS_MAIN(TestMediaPack)
#include "tst_mediapack.moc"
