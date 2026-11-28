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
    // O nome do programa vem da thread de conversão; o sinal sai na thread deste objeto.
    const auto attempting = [this](const QString &program) {
        QMetaObject::invokeMethod(this, [this, program] { emit this->attempting(program); }, Qt::QueuedConnection);
    };
    m_watcher.setFuture(QtConcurrent::run(
        &m_pool, [this, conversion, attempting] { return conversion.run(m_converters, m_canceled, attempting); }));
}

} // namespace fourclip
