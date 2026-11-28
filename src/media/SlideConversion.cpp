#include "SlideConversion.h"

#include "ConversionProcess.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

namespace fourclip {

SlideConversion::Result SlideConversion::run(const SlideConverters &converters, const std::atomic_bool &canceled,
    const std::function<void(const QString &)> &attempting) const
{
    QDir().mkpath(QFileInfo(pdf).absolutePath());
    const QString partial = pdf + QStringLiteral(".part.pdf");
    Result result {Outcome::NoConverter, {}};
    for (const auto &converter : converters) {
        if (!converter->canOpen(source))
            continue;
        attempting(converter->name());
        QFile::remove(partial);
        const SlideConverter::Result attempt = converter->convert({source, partial, timeout, &canceled});
        if (canceled.load())
            return {Outcome::Canceled, result.errors};
        if (attempt.converted && publish(partial))
            return {Outcome::Converted, result.errors};
        result.outcome = Outcome::Failed;
        const QString error = attempt.converted ? ConversionProcess::missingPdf().error : attempt.error;
        result.errors.append(QStringLiteral("%1: %2").arg(converter->name(), error));
    }
    QFile::remove(partial);
    return result;
}

bool SlideConversion::publish(const QString &partial) const
{
    if (QFileInfo(partial).size() <= 0)
        return false;
    QFile::remove(pdf);
    return QFile::rename(partial, pdf);
}

} // namespace fourclip
