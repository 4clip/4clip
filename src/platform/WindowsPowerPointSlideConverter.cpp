#include "WindowsPowerPointSlideConverter.h"

#include "ConversionProcess.h"

#include <QDir>
#include <QFileInfo>
#include <QSettings>

namespace fourclip {

namespace {

// Caminhos e tamanho chegam por variável de ambiente, nunca colados no script: aspas e acentos
// do nome do arquivo não quebram o comando. Os scripts não têm aspas duplas (o QProcess as
// escaparia na linha de comando).
QString scriptFor(const QString &exportCommands)
{
    return QStringLiteral("$ErrorActionPreference = 'Stop';"
                          "$app = New-Object -ComObject PowerPoint.Application;"
                          "$opened = $app.Presentations.Count;"
                          "try {"
                          " $doc = $app.Presentations.Open($env:FOURCLIP_SLIDES_SOURCE, $true, $false, $false);"
                          " try { %1 } finally { $doc.Close() }"
                          "} finally { if ($opened -eq 0) { $app.Quit() } }")
        .arg(exportCommands);
}

// Cada slide visível em PNG, mantendo a proporção do slide (PageSetup) dentro do tamanho
// pedido. Os nomes page-001.png… são os do SlidePageFolder.
QString imageCommands()
{
    return QStringLiteral("$setup = $doc.PageSetup;"
                          "$scale = [Math]::Min([double]$env:FOURCLIP_SLIDES_WIDTH / $setup.SlideWidth,"
                          " [double]$env:FOURCLIP_SLIDES_HEIGHT / $setup.SlideHeight);"
                          "$width = [int]($setup.SlideWidth * $scale);"
                          "$height = [int]($setup.SlideHeight * $scale);"
                          "$shown = @($doc.Slides | Where-Object { $_.SlideShowTransition.Hidden -eq 0 });"
                          "$page = 0;"
                          "foreach ($slide in $shown) {"
                          " $page++;"
                          " $file = Join-Path $env:FOURCLIP_SLIDES_FOLDER ('page-{0:D3}.png' -f $page);"
                          " $slide.Export($file, 'PNG', $width, $height);"
                          " [Console]::Out.WriteLine('progress ' + $page + ' ' + $shown.Count)"
                          "}");
}

} // namespace

WindowsPowerPointSlideConverter::WindowsPowerPointSlideConverter(Export exportWith)
    : m_export(std::move(exportWith))
{ }

std::unique_ptr<SlideConverter> WindowsPowerPointSlideConverter::images()
{
    return std::make_unique<WindowsPowerPointSlideConverter>(Export {Output::Images, imageCommands()});
}

std::unique_ptr<SlideConverter> WindowsPowerPointSlideConverter::pdf()
{
    constexpr int SaveAsPdf = 32; // ppSaveAsPDF
    return std::make_unique<WindowsPowerPointSlideConverter>(
        Export {Output::Pdf, QStringLiteral("$doc.SaveAs($env:FOURCLIP_SLIDES_PDF, %1)").arg(SaveAsPdf)});
}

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
        {QStringLiteral("-NoProfile"), QStringLiteral("-NonInteractive"), QStringLiteral("-Command"),
            scriptFor(m_export.commands)}};
    command.environment.insert(QStringLiteral("FOURCLIP_SLIDES_SOURCE"), QDir::toNativeSeparators(job.source));
    command.environment.insert(QStringLiteral("FOURCLIP_SLIDES_PDF"), QDir::toNativeSeparators(job.pdf));
    command.environment.insert(QStringLiteral("FOURCLIP_SLIDES_FOLDER"), QDir::toNativeSeparators(job.pagesFolder));
    command.environment.insert(QStringLiteral("FOURCLIP_SLIDES_WIDTH"), QString::number(job.pageSize.width()));
    command.environment.insert(QStringLiteral("FOURCLIP_SLIDES_HEIGHT"), QString::number(job.pageSize.height()));
    return ConversionProcess::run(command, job);
}

} // namespace fourclip
