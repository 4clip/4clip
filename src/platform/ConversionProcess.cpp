#include "ConversionProcess.h"

#include <QElapsedTimer>
#include <QProcess>

namespace fourclip {

namespace {

constexpr int PollMs = 100;
constexpr qsizetype MaxErrorChars = 200; // o resto do stderr não ajuda o operador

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

    QElapsedTimer clock;
    clock.start();
    while (process.state() != QProcess::NotRunning && !process.waitForFinished(PollMs)) {
        if (canceled(job) || clock.durationElapsed() > job.timeout) {
            process.kill();
            process.waitForFinished();
            return {false, canceled(job) ? tr("cancelada") : tr("passou do tempo-limite")};
        }
    }
    if (process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0)
        return {true, {}};
    return {false, failure(process.readAllStandardError(), process.exitCode())};
}

SlideConverter::Result ConversionProcess::missingPdf()
{
    return {false, tr("o PDF não foi gerado")};
}

QString ConversionProcess::failure(const QByteArray &errorOutput, int exitCode)
{
    const QString detail = QString::fromUtf8(errorOutput).simplified().left(MaxErrorChars);
    return detail.isEmpty() ? tr("o programa terminou com o código %1").arg(exitCode) : detail;
}

} // namespace fourclip
