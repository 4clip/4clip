#pragma once

#include "CloudClock.h"
#include "CloudSettingsController.h"
#include "CloudUploadController.h"
#include "FakeS3Server.h"
#include "MemorySecretStore.h"
#include "UploadQueueStore.h"

#include <QFile>
#include <QNetworkAccessManager>
#include <QPointer>
#include <QSettings>
#include <QTemporaryDir>
#include <QTimer>

#include <algorithm>
#include <memory>
#include <utility>

namespace fourclip::test {

// Relógio do envio sem esperar de verdade: espera zero roda no laço de eventos; as outras
// ficam guardadas até advance(). `earlyMs` faz cada espera disparar antes da hora, como o
// QTimer "coarse" do sistema (até 5% antes) ou um ajuste do relógio de parede.
class FakeCloudClock final : public CloudClock
{
public:
    QDateTime current {QDate(2026, 11, 15), QTime(10, 0)};
    qint64 monotonic = 0;
    qint64 earlyMs = 0;

    QDateTime now() const override { return current; }
    qint64 monotonicMs() const override { return monotonic; }
    void schedule(qint64 delayMs, QObject *context, std::function<void()> task) override
    {
        if (delayMs <= 0) {
            QTimer::singleShot(0, context, std::move(task));
            return;
        }
        m_tasks.append({monotonic + std::max<qint64>(1, delayMs - earlyMs), context, std::move(task)});
    }
    void advance(qint64 ms)
    {
        monotonic += ms;
        current = current.addMSecs(ms);
        QList<Task> due;
        for (qsizetype i = m_tasks.size() - 1; i >= 0; --i) {
            if (m_tasks.at(i).dueMs <= monotonic)
                due.prepend(m_tasks.takeAt(i));
        }
        std::stable_sort(due.begin(), due.end(), [](const Task &a, const Task &b) { return a.dueMs < b.dueMs; });
        for (const Task &task : std::as_const(due)) {
            if (task.context)
                task.run();
        }
    }
    qsizetype waiting() const { return m_tasks.size(); }

private:
    struct Task
    {
        qint64 dueMs = 0;
        QPointer<QObject> context;
        std::function<void()> run;
    };
    QList<Task> m_tasks;
};

// O que os testes do envio montam: servidor S3 falso, relógio falso, QSettings e fila num
// diretório temporário, segredos em memória. Partes pequenas (64 KiB) para testar rápido.
struct CloudRig
{
    static constexpr qint64 PartSize = 64 * 1024;

    QTemporaryDir dir;
    FakeS3Server server;
    FakeCloudClock clock;
    QNetworkAccessManager network;
    MemorySecretStore secrets;
    std::unique_ptr<QSettings> settings {
        std::make_unique<QSettings>(dir.filePath(QStringLiteral("settings.ini")), QSettings::IniFormat)};
    std::unique_ptr<CloudSettingsController> setup; // App.cloudSettings
    std::unique_ptr<CloudUploadController> controller; // App.cloudUpload

    QString queueFile() const { return dir.filePath(QStringLiteral("fila/uploads.json")); }

    CloudSettings cloudSettings() const
    {
        CloudSettings cloud;
        cloud.enabled = true;
        cloud.s3.endpoint = server.endpoint();
        cloud.s3.bucket = server.bucket;
        cloud.s3.region = server.region;
        cloud.s3.accessKey = server.accessKey;
        return cloud;
    }

    void createController()
    {
        closeApp();
        // Sem client ID do Google e com os endereços dele num lugar fechado: nada sai daqui.
        const QUrl closed(QStringLiteral("http://127.0.0.1:9"));
        setup = std::make_unique<CloudSettingsController>(CloudSettingsController::Dependencies {settings.get(),
            &secrets, &network, &clock, {PartSize}, {}, {closed, closed, closed, closed, closed}, {}, {}});
        controller = std::make_unique<CloudUploadController>(CloudUploadController::Dependencies {setup.get(), &clock, queueFile()});
    }

    // Fechar o 4clip: a fila primeiro, depois as opções.
    void closeApp()
    {
        controller.reset();
        setup.reset();
    }

    void configure(const CloudSettings &cloud)
    {
        setup->saveS3Secret(server.secret);
        setup->setSettings(cloud);
    }

    bool enqueue(const QString &path, UploadJob::Kind kind, const QString &preset) const
    {
        return controller->enqueue({path, kind, preset, {}});
    }

    // Arquivo com bytes que mudam a cada posição (partes trocadas não passariam).
    QString makeFile(const QString &name, qint64 size) const
    {
        QByteArray data(size, Qt::Uninitialized);
        for (qint64 i = 0; i < size; ++i)
            data[i] = static_cast<char>((i * 31 + i / 7) & 0xFF);
        const QString path = dir.filePath(name);
        QFile file(path);
        if (file.open(QIODevice::WriteOnly))
            file.write(data);
        return path;
    }

    static QByteArray contents(const QString &path)
    {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }

    // A fila como ficou gravada no disco (a fila grava a cada mudança).
    QList<UploadJob> jobs() const { return UploadQueueStore(queueFile()).load(); }
    UploadJob onlyJob() const { return jobs().value(0); }
};

} // namespace fourclip::test
