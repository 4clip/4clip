#include "AppleScriptSlideConverter.h"

#include "ConversionProcess.h"

#include <QFileInfo>

namespace fourclip {

namespace {

// Linhas comuns aos dois programas, em volta do comando que exporta.
QStringList scriptFor(const QString &application, const QStringList &exportLines)
{
    QStringList script {
        QStringLiteral("on run argv"),
        QStringLiteral("set src to POSIX file (item 1 of argv)"),
        QStringLiteral("set dst to POSIX file (item 2 of argv)"),
        QStringLiteral("set wasRunning to application \"%1\" is running").arg(application),
        QStringLiteral("tell application \"%1\"").arg(application),
    };
    script.append(exportLines);
    script.append(
        {QStringLiteral("if not wasRunning then quit"), QStringLiteral("end tell"), QStringLiteral("end run")});
    return script;
}

} // namespace

AppleScriptSlideConverter::AppleScriptSlideConverter(Program program)
    : m_program(std::move(program))
{ }

std::unique_ptr<SlideConverter> AppleScriptSlideConverter::keynote()
{
    const QString app = QStringLiteral("Keynote");
    return std::make_unique<AppleScriptSlideConverter>(Program {
        app,
        QStringLiteral("/Applications/Keynote.app"),
        {QStringLiteral("pptx"), QStringLiteral("ppt"), QStringLiteral("key")},
        scriptFor(app,
            {QStringLiteral("set doc to open src"), QStringLiteral("export doc to dst as PDF"),
                QStringLiteral("close doc saving no")}),
    });
}

std::unique_ptr<SlideConverter> AppleScriptSlideConverter::powerPoint()
{
    const QString app = QStringLiteral("Microsoft PowerPoint");
    return std::make_unique<AppleScriptSlideConverter>(Program {
        QStringLiteral("PowerPoint"),
        QStringLiteral("/Applications/Microsoft PowerPoint.app"),
        {QStringLiteral("pptx"), QStringLiteral("ppt"), QStringLiteral("odp")},
        scriptFor(app,
            {QStringLiteral("open src"), QStringLiteral("set doc to active presentation"),
                QStringLiteral("save doc in dst as save as PDF"), QStringLiteral("close doc saving no")}),
    });
}

bool AppleScriptSlideConverter::canOpen(const QString &source) const
{
    return QFileInfo(m_program.bundle).isDir()
        && m_program.suffixes.contains(QFileInfo(source).suffix(), Qt::CaseInsensitive);
}

SlideConverter::Result AppleScriptSlideConverter::convert(const Job &job) const
{
    QStringList arguments;
    for (const QString &line : m_program.script)
        arguments << QStringLiteral("-e") << line;
    arguments << job.source << job.pdf;
    return ConversionProcess::run({QStringLiteral("/usr/bin/osascript"), arguments}, job);
}

} // namespace fourclip
