#include "ConversionProcess.h"

#include <QElapsedTimer>
#include <QList>
#include <QProcess>

namespace fourclip {

namespace {

constexpr int PollMs = 100;
constexpr qsizetype MaxErrorChars = 200; // o resto do stderr não ajuda o operador
constexpr qsizetype ProgressFields = 3; // "progress", feitos, total

bool canceled(const SlideConverter::Job &job)
{
    return job.canceled && job.canceled->load();
}

} // namespace

SlideConverter::Result ConversionProcess::run(const Command &command, const SlideConverter::Job &job)
{
    QProcess process;
    process.setProcessEnvironment(command.environment);
    process.start(command.program, command.arguments);
    if (!process.waitForStarted())
        return {false, tr("o programa não abriu")};
    process.closeWriteChannel();
    if (!waitForExit(process, job))
        return stop(process, job);
    if (process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0)
        return {true, {}};
    return {false, failure(process.readAllStandardError(), process.exitCode())};
}

SlideConverter::Result ConversionProcess::missingPdf()
{
    return {false, tr("o PDF não foi gerado")};
}

SlideConverter::Result ConversionProcess::missingSlides()
{
    return {false, tr("nenhum slide foi gravado")};
}

std::optional<ConversionProcess::Progress> ConversionProcess::parseProgress(const QByteArray &line)
{
    const QList<QByteArray> fields = line.simplified().split(' ');
    if (fields.size() != ProgressFields || fields.constFirst() != QByteArrayLiteral("progress"))
        return std::nullopt;
    bool doneRead = false;
    bool totalRead = false;
    const Progress progress {fields.at(1).toInt(&doneRead), fields.at(2).toInt(&totalRead)};
    if (!doneRead || !totalRead || progress.done < 0 || progress.done > progress.total)
        return std::nullopt;
    return progress;
}

// true quando o programa terminou; false quando foi cancelado ou ficou mudo além do tempo-limite.
bool ConversionProcess::waitForExit(QProcess &process, const SlideConverter::Job &job)
{
    QElapsedTimer quiet; // desde o último sinal de vida
    quiet.start();
    while (process.state() != QProcess::NotRunning && !process.waitForFinished(PollMs)) {
        if (readProgress(process, job))
            quiet.restart();
        if (canceled(job) || quiet.durationElapsed() > job.timeout)
            return false;
    }
    readProgress(process, job); // as linhas que chegaram junto com o fim
    return true;
}

// Passa adiante o andamento das linhas completas que chegaram; true se chegou alguma.
bool ConversionProcess::readProgress(QProcess &process, const SlideConverter::Job &job)
{
    bool heard = false;
    while (process.canReadLine()) {
        heard = true;
        const std::optional<Progress> progress = parseProgress(process.readLine());
        if (progress && job.progress)
            job.progress(progress->done, progress->total);
    }
    return heard;
}

SlideConverter::Result ConversionProcess::stop(QProcess &process, const SlideConverter::Job &job)
{
    process.kill();
    process.waitForFinished();
    return {false, canceled(job) ? tr("cancelada") : tr("passou do tempo-limite")};
}

QString ConversionProcess::failure(const QByteArray &errorOutput, int exitCode)
{
    const QString detail = QString::fromUtf8(errorOutput).simplified().left(MaxErrorChars);
    return detail.isEmpty() ? tr("o programa terminou com o código %1").arg(exitCode) : detail;
}

} // namespace fourclip
