#pragma once

#include "FormatMeasurement.h"

#include <QDateTime>
#include <QList>
#include <QPointer>
#include <QSettings>

namespace fourclip {

// Último teste de desempenho deste computador (não do preset: o mesmo preset roda em outro
// computador), no QSettings do 4clip: "performanceTest/testedAt" e "performanceTest/samples".
class PerformanceTestStore
{
public:
    struct Result
    {
        QDateTime testedAt;
        QList<FormatMeasurement> samples;
    };

    explicit PerformanceTestStore(QSettings *settings);

    // Vazio quando nunca houve teste (ou o guardado não vale: sem data ou sem formatos).
    Result load() const;
    void save(const Result &result);

private:
    QPointer<QSettings> m_settings;
};

} // namespace fourclip
