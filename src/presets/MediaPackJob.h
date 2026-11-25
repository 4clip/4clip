#pragma once

#include "MediaCopier.h"
#include "MediaPackPlan.h"

#include <QObject>
#include <QPointer>
#include <QString>
#include <QThread>

#include <atomic>

namespace fourclip {

// Roda o MediaCopier numa thread própria: copiar gigabytes não trava a interface nem o vídeo.
// `progressed` chega na thread de quem criou o job; `finished` vem uma vez, no fim.
class MediaPackJob : public QObject
{
    Q_OBJECT

public:
    explicit MediaPackJob(MediaPackPlan plan, QObject *parent = nullptr);
    ~MediaPackJob() override;

    void start();
    // Para no próximo pedaço; `finished` vem com Cancelled.
    void cancel() { m_cancel = true; }

signals:
    void progressed(qint64 copiedBytes, qint64 totalBytes);
    void finished(fourclip::MediaCopier::Result result, const QString &error);

private:
    void run();

    MediaPackPlan m_plan;
    std::atomic_bool m_cancel = false;
    QPointer<QThread> m_thread;
    MediaCopier::Result m_result = MediaCopier::Result::Failed;
    QString m_error;
};

} // namespace fourclip
