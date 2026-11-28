#include "WindowsPowerPointSlideConverter.h"

#include "ConversionProcess.h"

#include <QDir>
#include <QFileInfo>
#include <QSettings>

namespace fourclip {

namespace {

// Caminhos chegam por variável de ambiente, nunca colados no script: aspas e acentos do nome
// do arquivo não quebram o comando.
QString script()
{
    return QStringLiteral("$ErrorActionPreference = 'Stop';"
                          "$app = New-Object -ComObject PowerPoint.Application;"
                          "$opened = $app.Presentations.Count;"
                          "$doc = $app.Presentations.Open($env:FOURCLIP_SLIDES_SOURCE, $true, $false, $false);"
                          "try { $doc.SaveAs($env:FOURCLIP_SLIDES_PDF, 32) } finally { $doc.Close() };"
                          "if ($opened -eq 0) { $app.Quit() }");
}

} // namespace

bool WindowsPowerPointSlideConverter::canOpen(const QString &source) const
{
    const QSettings registry(QStringLiteral("HKEY_CLASSES_ROOT\\PowerPoint.Application"), QSettings::NativeFormat);
    const QString suffix = QFileInfo(source).suffix().toLower();
    return registry.childGroups().contains(QStringLiteral("CLSID"), Qt::CaseInsensitive)
        && (suffix == QLatin1String("pptx") || suffix == QLatin1String("ppt") || suffix == QLatin1String("odp"));
}

SlideConverter::Result WindowsPowerPointSlideConverter::convert(const Job &job) const
{
    ConversionProcess::Command command {QStringLiteral("powershell.exe"),
        {QStringLiteral("-NoProfile"), QStringLiteral("-NonInteractive"), QStringLiteral("-Command"), script()}};
    command.environment.insert(QStringLiteral("FOURCLIP_SLIDES_SOURCE"), QDir::toNativeSeparators(job.source));
    command.environment.insert(QStringLiteral("FOURCLIP_SLIDES_PDF"), QDir::toNativeSeparators(job.pdf));
    return ConversionProcess::run(command, job);
}

} // namespace fourclip
