#pragma once

#include <QJsonObject>
#include <QObject>
#include <QPointer>

namespace take {

class CloudUploadController;
struct UploadJob;

// Eventos de webhook do envio para a nuvem: recording.uploaded (com o link do Drive ou o balde e
// a chave do S3) e recording.upload_failed (desistiu depois das tentativas automáticas).
class CloudWebhookEvents : public QObject
{
    Q_OBJECT

public:
    explicit CloudWebhookEvents(CloudUploadController *cloud, QObject *parent = nullptr);

    // `data` dos eventos (públicos para os exemplos e testes).
    static QJsonObject uploadedData(const UploadJob &job);
    static QJsonObject failedData(const UploadJob &job);

signals:
    void occurred(const QString &event, const QJsonObject &data);

private:
    void publish(const QString &event, const QString &jobId);

    QPointer<CloudUploadController> m_cloud;
};

} // namespace take
