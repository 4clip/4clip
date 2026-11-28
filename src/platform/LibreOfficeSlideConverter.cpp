#include "LibreOfficeSlideConverter.h"

#include "ConversionProcess.h"
#include "SlideFiles.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QUrl>

namespace fourclip {

namespace {

const QStringList &installedPrograms()
{
    static const QStringList paths {
        QStringLiteral("/Applications/LibreOffice.app/Contents/MacOS/soffice"),
        QStringLiteral("C:/Program Files/LibreOffice/program/soffice.exe"),
        QStringLiteral("C:/Program Files (x86)/LibreOffice/program/soffice.exe"),
        QStringLiteral("/usr/bin/soffice"),
        QStringLiteral("/usr/bin/libreoffice"),
    };
    return paths;
}

} // namespace

QString LibreOfficeSlideConverter::program()
{
    for (const QString &name : {QStringLiteral("soffice"), QStringLiteral("libreoffice")}) {
        const QString found = QStandardPaths::findExecutable(name);
        if (!found.isEmpty())
            return found;
    }
    for (const QString &path : installedPrograms()) {
        if (QFileInfo(path).isExecutable())
            return path;
    }
    return {};
}

bool LibreOfficeSlideConverter::canOpen(const QString &source) const
{
    return SlideFiles::isPresentation(source) && !program().isEmpty();
}

// O soffice grava <nome do original>.pdf na pasta de saída; ele vai depois para job.pdf.
SlideConverter::Result LibreOfficeSlideConverter::convert(const Job &job) const
{
    QTemporaryDir work;
    if (!work.isValid())
        return {false, work.errorString()};
    const QString profile = QUrl::fromLocalFile(work.filePath(QStringLiteral("profile"))).toString();
    const QStringList arguments {QStringLiteral("-env:UserInstallation=") + profile, QStringLiteral("--headless"),
        QStringLiteral("--convert-to"), QStringLiteral("pdf"), QStringLiteral("--outdir"), work.path(), job.source};
    Result result = ConversionProcess::run({program(), arguments}, job);
    if (!result.converted)
        return result;

    const QString output
        = QDir(work.path()).filePath(QFileInfo(job.source).completeBaseName() + QStringLiteral(".pdf"));
    if (!QFileInfo::exists(output))
        return ConversionProcess::missingPdf(); // o soffice sai com 0 mesmo quando não abre o arquivo
    QFile::remove(job.pdf);
    if (!QFile::rename(output, job.pdf) && !QFile::copy(output, job.pdf))
        return {false, QFile(job.pdf).errorString()};
    return result;
}

} // namespace fourclip
