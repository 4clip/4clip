#include "LocalCleanup.h"
#include "UploadQueue.h"
#include "UploadQueueModel.h"

#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTranslator>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;

namespace {

const QDateTime Now(QDate(2026, 11, 15), QTime(10, 0));

UploadJob job(const QString &path, UploadJob::State state = UploadJob::State::Pending)
{
    UploadJob created = UploadJob::create(path, 4, UploadJob::Kind::Program, QStringLiteral("s3"));
    created.state = state;
    return created;
}

// "Inglês" de mentira para os testes: o mesmo texto com um prefixo.
class PrefixTranslator final : public QTranslator
{
public:
    bool isEmpty() const override { return false; }
    QString translate(const char *, const char *sourceText, const char *, int) const override
    {
        return QStringLiteral("EN ") + QString::fromUtf8(sourceText);
    }
};

} // namespace

// Fila persistente (JSON, sobrevive ao fechar), ordem e espera das tentativas, e a limpeza
// local com relógio fixo (só confirmado, só com a opção, só depois de N dias).
class TestUploadQueue : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir dir;

    QString file() const { return dir.filePath(QStringLiteral("uploads.json")); }
    QString makeFile(const QString &name) const
    {
        QFile out(dir.filePath(name));
        if (out.open(QIODevice::WriteOnly))
            out.write("1234");
        return out.fileName();
    }

private slots:
    void init() { QFile::remove(file()); }

    void jobsSurviveARestart()
    {
        UploadJob sending = job(QStringLiteral("/gravacoes/a.mp4"), UploadJob::State::Uploading);
        sending.kind = UploadJob::Kind::Iso;
        sending.presetName = QStringLiteral("Evento de domingo");
        sending.recordedAt = Now;
        sending.bytesSent = 2;
        sending.resumeState = {{QStringLiteral("uploadId"), QStringLiteral("abc")}};
        sending.attempts = 2;
        sending.nextAttemptAt = Now.addSecs(120);
        sending.restarts = 1;
        sending.error = CloudMessage::of("S3Destination", "Sem conexão com o servidor: %1", {QStringLiteral("tempo esgotado")});
        UploadJob sent = job(QStringLiteral("/gravacoes/b.mp4"), UploadJob::State::Uploaded);
        sent.kind = UploadJob::Kind::Replay;
        sent.location = {QStringLiteral("s3"), QStringLiteral("balde"), QStringLiteral("x/b.mp4"), QStringLiteral("http://l")};
        sent.confirmedAt = Now;
        {
            UploadQueue queue {UploadQueueStore(file())};
            QVERIFY(queue.add(sending));
            QVERIFY(queue.add(sent));
        }
        UploadQueue reopened {UploadQueueStore(file())};
        reopened.load();
        QCOMPARE(reopened.jobs().size(), 2);
        const UploadJob first = reopened.jobs().at(0);
        QCOMPARE(first.state, UploadJob::State::Paused); // enviava ao fechar: retoma
        QCOMPARE(first.kind, UploadJob::Kind::Iso);
        QCOMPARE(first.presetName, sending.presetName);
        QCOMPARE(first.recordedAt, Now);
        QCOMPARE(first.bytesSent, 2);
        QCOMPARE(first.resumeState, sending.resumeState);
        QCOMPARE(first.attempts, 2);
        QCOMPARE(first.restarts, 1);
        QCOMPARE(first.nextAttemptAt, Now.addSecs(120));
        QVERIFY(first.error == sending.error);
        QCOMPARE(first.error.text(), QStringLiteral("Sem conexão com o servidor: tempo esgotado"));
        const UploadJob second = reopened.jobs().at(1);
        QCOMPARE(second.state, UploadJob::State::Uploaded);
        QCOMPARE(second.kind, UploadJob::Kind::Replay);
        QCOMPARE(second.location.path, QStringLiteral("x/b.mp4"));
        QCOMPARE(second.location.link, QStringLiteral("http://l"));
        QCOMPARE(second.confirmedAt, Now);
    }

    // O erro vai para o disco sem traduzir (contexto, texto-fonte e valores) e a tela traduz na
    // hora: trocar o idioma retraduz a fila, avisando só o papel do erro.
    void errorIsStoredUntranslatedAndRetranslatedOnLanguageChange()
    {
        UploadQueue queue {UploadQueueStore(file())};
        UploadJob failed = job(QStringLiteral("/gravacoes/a.mp4"), UploadJob::State::Failed);
        failed.error = CloudMessage::of("UploadRunner", "O arquivo %1 não existe mais.", {QStringLiteral("/gravacoes/a.mp4")});
        queue.add(failed);
        QFile saved(file());
        QVERIFY(saved.open(QIODevice::ReadOnly));
        const QJsonArray jobs = QJsonDocument::fromJson(saved.readAll()).object().value(QStringLiteral("jobs")).toArray();
        const QJsonObject error = jobs.first().toObject().value(QStringLiteral("error")).toObject();
        QCOMPARE(error.value(QStringLiteral("source")).toString(), QStringLiteral("O arquivo %1 não existe mais."));

        UploadQueueModel model(&queue);
        QCOMPARE(model.index(0).data(UploadQueueModel::ErrorRole).toString(), QStringLiteral("O arquivo /gravacoes/a.mp4 não existe mais."));
        QSignalSpy changed(&model, &QAbstractItemModel::dataChanged);
        PrefixTranslator english;
        QCoreApplication::installTranslator(&english);
        model.retranslate();
        const QString translated = model.index(0).data(UploadQueueModel::ErrorRole).toString();
        QCoreApplication::removeTranslator(&english);
        QCOMPARE(changed.size(), 1);
        QCOMPARE(changed.first().at(2).value<QList<int>>(), QList<int> {UploadQueueModel::ErrorRole});
        QCOMPARE(translated, QStringLiteral("EN O arquivo /gravacoes/a.mp4 não existe mais."));
    }

    void oldQueueWithATranslatedErrorStillOpens()
    {
        QJsonObject json = job(QStringLiteral("/a.mp4"), UploadJob::State::Failed).toJson();
        json.insert(QStringLiteral("error"), QStringLiteral("O servidor respondeu 403."));
        const std::optional<UploadJob> loaded = UploadJob::fromJson(json);
        QVERIFY(loaded);
        QCOMPARE(loaded->error.text(), QStringLiteral("O servidor respondeu 403."));
    }

    void unreadableFileIsAnEmptyQueue()
    {
        QFile out(file());
        QVERIFY(out.open(QIODevice::WriteOnly));
        out.write("{ isto não é json");
        out.close();
        UploadQueue queue {UploadQueueStore(file())};
        queue.load();
        QVERIFY(queue.jobs().isEmpty());
    }

    void sameFileTwiceIsRefusedUnlessItFailed()
    {
        UploadQueue queue {UploadQueueStore()};
        QSignalSpy added(&queue, &UploadQueue::jobAdded);
        QVERIFY(queue.add(job(QStringLiteral("/a.mp4"))));
        QVERIFY(!queue.add(job(QStringLiteral("/a.mp4"))));
        UploadJob failed = queue.jobs().first();
        failed.state = UploadJob::State::Failed;
        queue.update(failed);
        QVERIFY(queue.add(job(QStringLiteral("/a.mp4"))));
        QCOMPARE(added.size(), 2);
    }

    void updatesAndRemovalsSignalTheRow()
    {
        UploadQueue queue {UploadQueueStore()};
        queue.add(job(QStringLiteral("/a.mp4")));
        queue.add(job(QStringLiteral("/b.mp4")));
        QSignalSpy changed(&queue, &UploadQueue::jobChanged);
        QSignalSpy removed(&queue, &UploadQueue::jobRemoved);
        UploadJob second = queue.jobs().at(1);
        second.bytesSent = 3;
        queue.update(second);
        queue.update(job(QStringLiteral("/desconhecido.mp4")));
        QCOMPARE(changed.size(), 1);
        QCOMPARE(changed.first().first().value<qsizetype>(), 1);
        queue.remove(queue.jobs().at(0).id);
        QCOMPARE(removed.first().first().value<qsizetype>(), 0);
        QCOMPARE(queue.jobs().size(), 1);
    }

    void pausedGoesFirstAndWaitingJobsWait()
    {
        UploadQueue queue {UploadQueueStore()};
        UploadJob waiting = job(QStringLiteral("/a.mp4"));
        waiting.nextAttemptAt = Now.addSecs(30);
        queue.add(waiting);
        queue.add(job(QStringLiteral("/b.mp4")));
        queue.add(job(QStringLiteral("/c.mp4"), UploadJob::State::Paused));
        queue.add(job(QStringLiteral("/d.mp4"), UploadJob::State::Uploaded));

        QCOMPARE(queue.nextReady(Now)->filePath, QStringLiteral("/c.mp4"));
        QCOMPARE(queue.nextAttemptAt(), Now.addSecs(30));
        UploadJob paused = queue.jobs().at(2);
        paused.state = UploadJob::State::Uploaded;
        queue.update(paused);
        QCOMPARE(queue.nextReady(Now)->filePath, QStringLiteral("/b.mp4"));
        queue.remove(queue.jobs().at(1).id);
        QVERIFY(!queue.nextReady(Now));
        QCOMPARE(queue.nextReady(Now.addSecs(30))->filePath, QStringLiteral("/a.mp4"));
    }

    void retriesWaitLongerEachTime()
    {
        QCOMPARE(UploadJob::retryDelayMs(1), 30'000);
        QCOMPARE(UploadJob::retryDelayMs(2), 120'000);
        QCOMPARE(UploadJob::retryDelayMs(3), 600'000);
        QCOMPARE(UploadJob::retryDelayMs(4), 1'800'000);
        QCOMPARE(UploadJob::retryDelayMs(5), 3'600'000);
        QCOMPARE(UploadJob::retryDelayMs(50), 3'600'000);
    }

    void cleanupDeletesOnlyConfirmedCopiesAfterNDays()
    {
        UploadQueue queue {UploadQueueStore(file())};
        UploadJob old = job(makeFile(QStringLiteral("velho.mp4")), UploadJob::State::Uploaded);
        old.confirmedAt = Now.addDays(-30);
        UploadJob recent = job(makeFile(QStringLiteral("novo.mp4")), UploadJob::State::Uploaded);
        recent.confirmedAt = Now.addDays(-29);
        UploadJob notSent = job(makeFile(QStringLiteral("falhou.mp4")), UploadJob::State::Failed);
        notSent.confirmedAt = Now.addDays(-90);
        for (const UploadJob &each : {old, recent, notSent})
            queue.add(each);
        LocalCleanup cleanup(&queue);

        QCOMPARE(cleanup.run({false, 30}, Now), 0); // padrão: nunca apagar
        QVERIFY(QFile::exists(old.filePath));

        QCOMPARE(cleanup.run({true, 30}, Now), 1);
        QVERIFY(!QFile::exists(old.filePath));
        QVERIFY(QFile::exists(recent.filePath));
        QVERIFY(QFile::exists(notSent.filePath));
        QVERIFY(queue.job(old.id)->localDeleted);
        QCOMPARE(cleanup.run({true, 30}, Now), 0);

        QCOMPARE(cleanup.run({true, 30}, Now.addDays(1)), 1);
        QVERIFY(!QFile::exists(recent.filePath));
    }

    void cleanupKeepsAFileThatChangedSinceTheUpload()
    {
        UploadQueue queue {UploadQueueStore()};
        UploadJob sent = job(makeFile(QStringLiteral("mesmo-nome.mp4")), UploadJob::State::Uploaded);
        sent.size = 99;
        sent.confirmedAt = Now.addDays(-40);
        queue.add(sent);
        QCOMPARE(LocalCleanup(&queue).run({true, 30}, Now), 0);
        QVERIFY(QFile::exists(sent.filePath));
    }
};

QTEST_GUILESS_MAIN(TestUploadQueue)
#include "tst_uploadqueue.moc"
