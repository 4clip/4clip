#include "PresetFiles.h"

#include "MissingMedia.h"
#include "ProjectSerializer.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>

namespace take {
namespace PresetFiles {

namespace {

QString tr(const char *text)
{
    return QCoreApplication::translate("PresetFiles", text);
}

// Nome de arquivo sem caracteres que algum sistema recusa.
QString safeFileName(const QString &name)
{
    static const QRegularExpression forbidden(QStringLiteral("[\\\\/:*?\"<>|]"));
    const QString cleaned = QString(name).replace(forbidden, QStringLiteral(" ")).simplified();
    return cleaned.isEmpty() ? tr("Preset") : cleaned;
}

} // namespace

bool save(const QString &path, const Project &project, QString *error)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(ProjectSerializer::toJson(project)) < 0 || !file.commit()) {
        *error = tr("Não foi possível salvar o preset em %1 (%2).").arg(path, file.errorString());
        return false;
    }
    return true;
}

bool load(const QString &path, Project *project, QString *error, QStringList *warnings)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        *error = tr("Não foi possível abrir %1 (%2).").arg(QFileInfo(path).fileName(), file.errorString());
        return false;
    }
    return ProjectSerializer::fromJson(file.readAll(), project, error, warnings);
}

std::optional<PresetSummary> summarize(const QString &path)
{
    Project project;
    QString error;
    if (!load(path, &project, &error))
        return std::nullopt;

    PresetSummary summary;
    summary.path = path;
    summary.name = project.name.isEmpty() ? QFileInfo(path).completeBaseName() : project.name;
    summary.description = project.description;
    summary.inputCount = int(project.inputs.size());
    summary.formatLabel = project.format.label();
    summary.modified = QFileInfo(path).lastModified();
    summary.missingFiles = int(MissingMedia::find(project).size());
    return summary;
}

QString defaultFolder()
{
    return QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + QStringLiteral("/Take");
}

QString suggestedPath(const QString &folder, const QString &name)
{
    return QStringLiteral("%1/%2.%3").arg(folder, safeFileName(name), QLatin1String(Extension));
}

} // namespace PresetFiles
} // namespace take
