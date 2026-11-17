#include "MissingMedia.h"

#include <QFileInfo>

namespace take {
namespace MissingMedia {

namespace {

const QString FileKey = QStringLiteral("file");

// Caminhos que o input usa: "file" e, nas listas, o "file" de cada item.
QStringList filesOf(const Input &input)
{
    QStringList files;
    const QString file = input.settings.value(FileKey).toString();
    if (!file.isEmpty())
        files.append(file);
    for (const QVariant &item : input.settings.value(QStringLiteral("items")).toList()) {
        const QString itemFile = item.toMap().value(FileKey).toString();
        if (!itemFile.isEmpty())
            files.append(itemFile);
    }
    return files;
}

} // namespace

QList<MissingFile> find(const Project &project)
{
    QList<MissingFile> missing;
    for (const Input &input : project.inputs) {
        for (const QString &file : filesOf(input)) {
            if (!QFileInfo::exists(file))
                missing.append({input.id, input.name, file});
        }
    }
    return missing;
}

} // namespace MissingMedia
} // namespace take
