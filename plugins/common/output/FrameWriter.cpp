#include "FrameWriter.h"

#include <QDir>
#include <QFile>
#include <QSaveFile>

#include <utility>

namespace take::plugincommon {

FrameWriter::FrameWriter(QString directory)
    : m_directory(std::move(directory))
{
    QDir dir(m_directory);
    dir.mkpath(QStringLiteral("."));
    // Quadros de uma execução anterior não servem mais.
    for (const QString &old : dir.entryList({QStringLiteral("*.png")}, QDir::Files))
        dir.remove(old);
}

QString FrameWriter::write(int inputId, const PresentationSetting &setting, const Slide &slide,
                           const RenderOptions &options)
{
    const QImage image = m_renderer.render(setting, slide, options);
    const QString path = QDir(m_directory).filePath(QStringLiteral("input-%1-%2.png").arg(inputId).arg(++m_counter));
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || !image.save(&file, "PNG") || !file.commit())
        return {};
    forget(inputId);
    m_current.insert(inputId, path);
    return path;
}

void FrameWriter::forget(int inputId)
{
    const QString previous = m_current.take(inputId);
    if (!previous.isEmpty())
        QFile::remove(previous);
}

} // namespace take::plugincommon
