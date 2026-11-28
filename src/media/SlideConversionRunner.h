#pragma once

#include "SlideConversion.h"

#include <QFutureWatcher>
#include <QObject>
#include <QThreadPool>

#include <atomic>

namespace fourclip {

// Roda uma SlideConversion por vez numa thread própria, fora da interface. Os programas de
// conversão (Keynote, LibreOffice) não lidam bem com duas conversões ao mesmo tempo.
// Destruir o executor cancela a conversão em curso e espera ela parar.
class SlideConversionRunner : public QObject
{
    Q_OBJECT

public:
    explicit SlideConversionRunner(SlideConverters converters, QObject *parent = nullptr);
    ~SlideConversionRunner() override;

    bool busy() const { return m_watcher.isRunning(); }
    // Ignorado se já há uma conversão rodando.
    void start(const SlideConversion &conversion);
    void cancel() { m_canceled = true; }

signals:
    void attempting(const QString &program);
    void finished(const fourclip::SlideConversion::Result &result);

private:
    SlideConverters m_converters;
    std::atomic_bool m_canceled {false};
    QThreadPool m_pool;
    QFutureWatcher<SlideConversion::Result> m_watcher;
};

} // namespace fourclip
