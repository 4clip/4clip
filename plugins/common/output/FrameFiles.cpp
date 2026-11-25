#include "FrameFiles.h"

#include <QDir>
#include <QFile>
#include <QImageWriter>
#include <QSaveFile>

#include <utility>

namespace fourclip::plugincommon {

FrameFiles::FrameFiles(QString directory, int compression)
    : m_directory(std::move(directory))
    , m_compression(compression)
{
    QDir dir(m_directory);
    dir.mkpath(QStringLiteral("."));
    // Quadros de uma execução anterior não servem mais.
    for (const QString &old : dir.entryList({QStringLiteral("*.png")}, QDir::Files))
        dir.remove(old);
}

QString FrameFiles::writeImage(int inputId, const QImage &image)
{
    const QString path = QDir(m_directory).filePath(QStringLiteral("input-%1-%2.png").arg(inputId).arg(++m_counter));
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return {};
    QImageWriter writer(&file, "png");
    if (m_compression >= 0)
        writer.setCompression(m_compression);
    if (!writer.write(image) || !file.commit())
        return {};
    forget(inputId);
    m_current.insert(inputId, path);
    return path;
}

void FrameFiles::forget(int inputId)
{
    const QString previous = m_current.take(inputId);
    if (!previous.isEmpty())
        QFile::remove(previous);
}

} // namespace fourclip::plugincommon
