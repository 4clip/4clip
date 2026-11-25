#include "MediaPackPlan.h"

#include "MediaPaths.h"

#include <QDir>
#include <QFileInfo>
#include <QSet>

namespace fourclip {

namespace {

// Um nome serve para a cópia de `source` se ninguém do plano o usa e, no disco, ou não existe
// ou já é a cópia em dia desse mesmo arquivo. Um arquivo diferente que já está na pasta
// (posto à mão, de um preset com o mesmo nome, de um original que mudou) nunca é sobrescrito.
bool isFree(const QString &name, const PackedFile &copy, const QSet<QString> &taken)
{
    return !taken.contains(name.toLower()) && (!QFileInfo::exists(copy.target) || copy.isUpToDate());
}

// O primeiro nome que serve: o do arquivo, ou com sufixo " (2)", " (3)"...
PackedFile freeTarget(const QFileInfo &file, const QString &inside, const QSet<QString> &taken)
{
    PackedFile copy{file.filePath(), inside + file.fileName(), file.size()};
    if (isFree(file.fileName(), copy, taken))
        return copy;
    const QString suffix = file.suffix().isEmpty() ? QString() : QLatin1Char('.') + file.suffix();
    for (int n = 2;; ++n) {
        const QString name = QStringLiteral("%1 (%2)%3").arg(file.completeBaseName()).arg(n).arg(suffix);
        copy.target = inside + name;
        if (isFree(name, copy, taken))
            return copy;
    }
}

PackedFile packedFile(const QString &file, const QString &inside, QSet<QString> &taken)
{
    const QFileInfo info(file);
    if (file.startsWith(inside))
        return {file, file, info.size()};
    const PackedFile copy = freeTarget(info, inside, taken);
    taken.insert(QFileInfo(copy.target).fileName().toLower());
    return copy;
}

} // namespace

bool PackedFile::isUpToDate() const
{
    if (QDir::cleanPath(source) == QDir::cleanPath(target))
        return true;
    const QFileInfo from(source);
    const QFileInfo to(target);
    const qint64 drift = from.lastModified().msecsTo(to.lastModified());
    return to.isFile() && to.size() == from.size() && qAbs(drift) <= MtimeToleranceMs;
}

QString MediaPackPlan::folderFor(const QString &presetPath)
{
    const QFileInfo preset(presetPath);
    return preset.absolutePath() + QLatin1Char('/') + preset.completeBaseName() + QString::fromUtf8(FolderSuffix);
}

bool MediaPackPlan::isPackedMedia(const QString &file, const QString &presetFolder)
{
    const QString base = QDir::cleanPath(presetFolder) + QLatin1Char('/');
    const QString clean = QDir::cleanPath(file);
    if (!clean.startsWith(base))
        return false;
    const QString inside = clean.mid(base.size());
    return inside.contains(QLatin1Char('/'))
        && inside.section(QLatin1Char('/'), 0, 0).endsWith(QString::fromUtf8(FolderSuffix));
}

MediaPackPlan MediaPackPlan::make(const QList<Input> &inputs, const QString &presetPath)
{
    return make(MediaPaths::filesOf(inputs), presetPath);
}

MediaPackPlan MediaPackPlan::make(const Project &project, const QString &presetPath)
{
    return make(MediaPaths::filesOf(project), presetPath);
}

MediaPackPlan MediaPackPlan::make(const QStringList &mediaFiles, const QString &presetPath)
{
    MediaPackPlan plan;
    plan.folder = folderFor(presetPath);
    const QString inside = plan.folder + QLatin1Char('/');
    QStringList existing;
    QSet<QString> taken;
    for (const QString &file : mediaFiles) {
        if (!QFileInfo(file).isFile())
            plan.missing.append(file);
        else
            existing.append(file);
        // Já empacotado antes: fica onde está, e o nome dele não vai para outro arquivo.
        if (file.startsWith(inside))
            taken.insert(QFileInfo(file).fileName().toLower());
    }
    for (const QString &file : std::as_const(existing))
        plan.files.append(packedFile(file, inside, taken));
    return plan;
}

qint64 MediaPackPlan::totalBytes() const
{
    qint64 total = 0;
    for (const PackedFile &file : files)
        total += file.bytes;
    return total;
}

qint64 MediaPackPlan::bytesToCopy() const
{
    qint64 total = 0;
    for (const PackedFile &file : files)
        total += file.isUpToDate() ? 0 : file.bytes;
    return total;
}

QHash<QString, QString> MediaPackPlan::targets() const
{
    QHash<QString, QString> map;
    for (const PackedFile &file : files)
        map.insert(file.source, file.target);
    return map;
}

} // namespace fourclip
