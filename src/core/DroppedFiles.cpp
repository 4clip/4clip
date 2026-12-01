#include "DroppedFiles.h"

#include "MediaItem.h"
#include "SlideFiles.h"

#include <QDir>
#include <QFileInfo>

#include <algorithm>

namespace fourclip {

namespace {

// Comparação natural de strings: "2.jpg" vem antes de "10.jpg".
// Implementação portável que não depende de locale do sistema.
bool naturalLessThan(const QString &a, const QString &b)
{
    int i = 0, j = 0;
    while (i < a.size() && j < b.size()) {
        const QChar ca = a[i], cb = b[j];
        if (ca.isDigit() && cb.isDigit()) {
            // Extrai os números e compara numericamente
            qsizetype numStartA = i, numStartB = j;
            while (i < a.size() && a[i].isDigit())
                ++i;
            while (j < b.size() && b[j].isDigit())
                ++j;
            const qulonglong numA = QStringView(a).mid(numStartA, i - numStartA).toULongLong();
            const qulonglong numB = QStringView(b).mid(numStartB, j - numStartB).toULongLong();
            if (numA != numB)
                return numA < numB;
        } else {
            if (ca != cb)
                return ca < cb;
            ++i;
            ++j;
        }
    }
    return a.size() < b.size();
}

} // namespace

bool DroppedFiles::kindOf(const QString &path, InputKind::Value *kind)
{
    if (SlideFiles::accepts(path)) {
        *kind = InputKind::Slides;
        return true;
    }
    MediaItem::Type type;
    if (!MediaItem::typeOf(path, &type))
        return false;
    *kind = type == MediaItem::Type::Image ? InputKind::Image : InputKind::Video;
    return true;
}

DroppedFiles DroppedFiles::fromPaths(const QStringList &paths)
{
    DroppedFiles result;
    for (const QString &path : paths)
        result.addPath(path);
    return result;
}

void DroppedFiles::addPath(const QString &path)
{
    const QFileInfo info(path);
    InputKind::Value kind;
    if (info.isDir())
        addFolder(path);
    else if (info.isFile() && kindOf(path, &kind))
        accepted.append({info.absoluteFilePath(), kind});
    else
        skipped.append(info.fileName().isEmpty() ? path : info.fileName());
}

void DroppedFiles::addFolder(const QString &path)
{
    QStringList names = QDir(path).entryList(QDir::Files | QDir::Readable);
    std::sort(names.begin(), names.end(), naturalLessThan);

    const qsizetype before = accepted.size();
    InputKind::Value kind;
    for (const QString &name : names) {
        const QString file = QDir(path).absoluteFilePath(name);
        if (kindOf(file, &kind))
            accepted.append({file, kind});
    }
    if (accepted.size() == before)
        skipped.append(QFileInfo(path).fileName());
}

} // namespace fourclip
