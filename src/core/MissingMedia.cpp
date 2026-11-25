#include "MissingMedia.h"

#include "MediaPaths.h"

#include <QFileInfo>

namespace fourclip {
namespace MissingMedia {

QList<MissingFile> find(const QList<Input> &inputs)
{
    QList<MissingFile> missing;
    for (const Input &input : inputs) {
        for (const QString &file : MediaPaths::filesOf(input)) {
            if (!QFileInfo::exists(file))
                missing.append({input.id, input.name, file});
        }
    }
    return missing;
}

QList<MissingFile> find(const Project &project)
{
    return find(project.inputs);
}

int countIn(const Input &input)
{
    int count = 0;
    for (const QString &file : MediaPaths::filesOf(input))
        count += QFileInfo::exists(file) ? 0 : 1;
    return count;
}

QStringList missingIn(const TransitionButtons &buttons)
{
    QStringList missing;
    for (const QString &file : MediaPaths::filesOf(buttons)) {
        if (!QFileInfo::exists(file))
            missing.append(file);
    }
    return missing;
}

} // namespace MissingMedia
} // namespace fourclip
