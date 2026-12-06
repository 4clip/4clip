#include "SlideConversionRunner.h"

#include <QtConcurrent/QtConcurrentRun>

namespace fourclip {

SlideConversionRunner::SlideConversionRunner(SlideConverters converters, QObject *parent)
    : QObject(parent)
    , m_converters(std::move(converters))
{
    m_pool.setMaxThreadCount(1);
    connect(&m_watcher, &QFutureWatcher<SlideConversion::Result>::finished, this,
        [this] { emit finished(m_watcher.result()); });
}

SlideConversionRunner::~SlideConversionRunner()
{
    cancel();
    m_watcher.waitForFinished();
}

void SlideConversionRunner::start(const SlideConversion &conversion)
{
    if (busy())
        return;
    m_canceled = false;
    SlideConversion::Listener listener;
    listener.attempting = [this](const QString &program) { post([this, program] { emit attempting(program); }); };
    listener.progress = [this](int done, int total) { post([this, done, total] { emit progress(done, total); }); };
    m_watcher.setFuture(QtConcurrent::run(
        &m_pool, [this, conversion, listener] { return conversion.run(m_converters, m_canceled, listener); }));
}

} // namespace fourclip
