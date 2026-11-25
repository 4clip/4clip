#include "PerformanceTestStore.h"

#include <QVariantList>

namespace fourclip {

namespace {

const QString TestedAtKey = QStringLiteral("performanceTest/testedAt");
const QString SamplesKey = QStringLiteral("performanceTest/samples");

} // namespace

PerformanceTestStore::PerformanceTestStore(QSettings *settings)
    : m_settings(settings)
{
}

PerformanceTestStore::Result PerformanceTestStore::load() const
{
    if (!m_settings)
        return {};
    Result result;
    result.testedAt = m_settings->value(TestedAtKey).toDateTime();
    for (const QVariant &entry : m_settings->value(SamplesKey).toList()) {
        const FormatMeasurement sample = FormatMeasurement::fromMap(entry.toMap());
        if (sample.isValid())
            result.samples.append(sample);
    }
    if (!result.testedAt.isValid() || result.samples.isEmpty())
        return {};
    return result;
}

void PerformanceTestStore::save(const Result &result)
{
    if (!m_settings)
        return;
    QVariantList samples;
    for (const FormatMeasurement &sample : result.samples)
        samples.append(sample.toMap());
    m_settings->setValue(TestedAtKey, result.testedAt);
    m_settings->setValue(SamplesKey, samples);
    m_settings->sync(); // o teste é raro e longo: não perder o resultado se o 4clip cair depois
}

} // namespace fourclip
