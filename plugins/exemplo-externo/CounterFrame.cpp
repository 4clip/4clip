#include "CounterFrame.h"

#include <QColor>
#include <QDir>
#include <QImage>
#include <QSaveFile>

#include <utility>

namespace exemplo {

namespace {

constexpr int HueStep = 47;
constexpr int FullCircle = 360;
constexpr int Saturation = 200;
constexpr int Value = 220;

} // namespace

CounterFrame::CounterFrame(QString folder)
    : m_folder(std::move(folder))
{
}

QString CounterFrame::write(int count) const
{
    QImage image(Width, Height, QImage::Format_RGB32);
    image.fill(QColor::fromHsv((count * HueStep) % FullCircle, Saturation, Value));
    const QString path = QDir(m_folder).filePath(QStringLiteral("contador-%1.png").arg(count % 2));
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || !image.save(&file, "PNG") || !file.commit())
        return {};
    return path;
}

} // namespace exemplo
