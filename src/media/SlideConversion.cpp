#include "SlideConversion.h"

#include "ConversionProcess.h"
#include "Logging.h"
#include "SlideDeck.h"
#include "SlidePageFolder.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

namespace fourclip {

SlideConversion::Result SlideConversion::run(const SlideConverters &converters, const std::atomic_bool &canceled,
    const Listener &listener) const
{
    const SlideConverter::Job job = jobFor(canceled, listener);
    Result result {Outcome::NoConverter, {}};
    for (const auto &converter : converters) {
        if (!converter->canOpen(source))
            continue;
        if (listener.attempting)
            listener.attempting(converter->name());
        const SlideConverter::Result attempt = converter->output() == SlideConverter::Output::Images
            ? toImages(*converter, job)
            : toPdf(*converter, job);
        if (attempt.converted)
            return {Outcome::Converted, result.errors};
        if (canceled.load())
            return {Outcome::Canceled, result.errors};
        result.outcome = Outcome::Failed;
        result.errors.append(QStringLiteral("%1: %2").arg(converter->name(), attempt.error));
    }
    return result;
}

SlideConverter::Job SlideConversion::jobFor(const std::atomic_bool &canceled, const Listener &listener) const
{
    SlideConverter::Job job;
    job.source = source;
    job.timeout = timeout;
    job.canceled = &canceled;
    job.progress = listener.progress;
    return job;
}

SlideConverter::Result SlideConversion::toPdf(const SlideConverter &converter, SlideConverter::Job job) const
{
    QDir().mkpath(QFileInfo(pdf).absolutePath());
    job.pdf = pdf + QStringLiteral(".part.pdf");
    QFile::remove(job.pdf);
    SlideConverter::Result result = converter.convert(job);
    if (result.converted && !publishPdf(job.pdf))
        result = ConversionProcess::missingPdf();
    QFile::remove(job.pdf);
    if (result.converted)
        prerender(job);
    return result;
}

// Sem marcador a pasta não vale: conversão cancelada, morta ou sem nenhuma imagem não deixa
// nada que pareça pronto.
SlideConverter::Result SlideConversion::toImages(const SlideConverter &converter, SlideConverter::Job job) const
{
    SlidePageFolder::reset(pagesFolder);
    job.pagesFolder = pagesFolder;
    job.pageSize = pageSize.expandedTo(MinimumImageSize);
    SlideConverter::Result result = converter.convert(job);
    if (result.converted && !SlidePageFolder::markComplete(pagesFolder, SlidePageFolder::writtenCount(pagesFolder)))
        result = ConversionProcess::missingSlides();
    if (!result.converted)
        QDir(pagesFolder).removeRecursively();
    return result;
}

bool SlideConversion::publishPdf(const QString &partial) const
{
    if (QFileInfo(partial).size() <= 0)
        return false;
    QFile::remove(pdf);
    return QFile::rename(partial, pdf);
}

// As páginas viram imagens aqui, fora da interface: quando o motor recria a fonte, elas já
// estão no cache do SlideDeck no tamanho do quadro e a tela não para. Se faltar alguma (erro,
// cancelado), o SlideDeck desenha o resto quando a fonte for criada.
void SlideConversion::prerender(const SlideConverter::Job &job) const
{
    if (pageSize.isEmpty())
        return;
    QString error;
    SlideDeck::renderPages(pdf, pageSize, &error, {job.progress, job.canceled});
    if (!error.isEmpty())
        qCWarning(lcApp) << "Páginas do PDF convertido não ficaram prontas:" << error;
}

} // namespace fourclip
