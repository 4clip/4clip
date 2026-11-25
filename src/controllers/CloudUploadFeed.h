#pragma once

#include "UploadJob.h"

#include <QObject>
#include <QPointer>
#include <QStringList>

namespace fourclip {

class CloudUploadController;
class Engine;
class MultiCorderController;
class OutputController;
class RecordingController;

// Leva ao envio para a nuvem o que acontece no resto do 4clip: cada arquivo do program que o
// motor fecha (partes da gravação dividida e o último), os ISOs quando o MultiCorder para,
// cada replay salvo, e se há transmissão no ar (pela opção padrão o envio espera ela parar).
// Quais tipos sobem e para onde é regra do CloudUploadController; daqui saem o preset aberto e
// o destino que ele escolheu (RecordingSettings::cloudDestination).
class CloudUploadFeed : public QObject
{
    Q_OBJECT

public:
    struct Parts
    {
        Engine *engine = nullptr;
        OutputController *output = nullptr;
        MultiCorderController *multiCorder = nullptr;
        RecordingController *recording = nullptr;
        CloudUploadController *cloud = nullptr;
    };

    explicit CloudUploadFeed(const Parts &parts, QObject *parent = nullptr);

private:
    void send(const QString &path, UploadJob::Kind kind);
    void sendAll(const QStringList &paths, UploadJob::Kind kind);
    void followStreaming();

    QPointer<OutputController> m_output;
    QPointer<RecordingController> m_recording;
    QPointer<CloudUploadController> m_cloud;
};

} // namespace fourclip
