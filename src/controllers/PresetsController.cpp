#include "PresetsController.h"

#include "Logging.h"
#include "MissingMedia.h"
#include "PresetFiles.h"
#include "ProjectTemplates.h"

#include <QFileInfo>
#include <QLocale>
#include <QUrl>

#include <utility>

namespace take {

namespace {

QVariantMap summaryToMap(const PresetSummary &summary, bool autoOpen)
{
    return {
        {QStringLiteral("path"), summary.path},
        {QStringLiteral("name"), summary.name},
        {QStringLiteral("description"), summary.description},
        {QStringLiteral("inputs"), summary.inputCount},
        {QStringLiteral("format"), summary.formatLabel},
        {QStringLiteral("when"), QLocale().toString(summary.modified, QLocale::ShortFormat)},
        {QStringLiteral("modified"), summary.modified},
        {QStringLiteral("folder"), QFileInfo(summary.path).absolutePath()},
        {QStringLiteral("missing"), summary.missingFiles},
        {QStringLiteral("autoOpen"), autoOpen},
    };
}

} // namespace

PresetsController::PresetsController(PresetHistory history, Hooks hooks, QObject *parent)
    : QObject(parent)
    , m_history(std::move(history))
    , m_hooks(std::move(hooks))
{
    Q_ASSERT(m_hooks.snapshot && m_hooks.open && m_hooks.rename);
    m_autosaveTimer.setInterval(AutosaveIntervalMs);
    connect(&m_autosaveTimer, &QTimer::timeout, this, &PresetsController::autosaveNow);
    m_autosaveTimer.start();
}

QVariantList PresetsController::recent() const
{
    QVariantList list;
    const QString autoOpen = m_history.autoOpen();
    for (const QString &path : m_history.recent()) {
        if (const auto summary = PresetFiles::summarize(path))
            list.append(summaryToMap(*summary, path == autoOpen));
    }
    return list;
}

QVariantList PresetsController::templates() const
{
    QVariantList list;
    for (const ProjectTemplate &model : ProjectTemplates::all()) {
        list.append(QVariantMap{{QStringLiteral("key"), model.key},
                                {QStringLiteral("name"), model.name},
                                {QStringLiteral("description"), model.description},
                                {QStringLiteral("tags"), model.tags}});
    }
    return list;
}

void PresetsController::setAutosave(bool on)
{
    if (autosave() == on)
        return;
    m_history.setAutosave(on);
    emit autosaveChanged();
}

QString PresetsController::defaultFolder() const
{
    return PresetFiles::defaultFolder();
}

bool PresetsController::openAtStartup()
{
    const QString path = m_history.autoOpen();
    return !path.isEmpty() && QFileInfo::exists(path) && openPreset(path);
}

bool PresetsController::save()
{
    return !m_currentPath.isEmpty() && write(m_currentPath, m_hooks.snapshot());
}

bool PresetsController::saveAs(const QString &path, const QString &name, const QString &description)
{
    Project project = m_hooks.snapshot();
    project.name = name.trimmed().isEmpty() ? project.name : name.trimmed();
    project.description = description.trimmed();
    if (!write(path, project))
        return false;
    m_hooks.rename(project.name, project.description);
    return true;
}

bool PresetsController::openPreset(const QString &path)
{
    Project project;
    QString error;
    QStringList warnings;
    if (!PresetFiles::load(path, &project, &error, &warnings)) {
        emit failed(error);
        return false;
    }
    m_hooks.open(project);
    for (const QString &warning : std::as_const(warnings))
        emit failed(warning);
    setCurrentPath(path);
    m_history.touch(path);
    emit recentChanged();
    qCInfo(lcSwitcher) << "Preset aberto:" << path;
    emit opened(path);
    return true;
}

void PresetsController::newFromTemplate(const QString &key)
{
    m_hooks.open(ProjectTemplates::create(key));
    setCurrentPath({});
}

void PresetsController::setAutoOpen(const QString &path, bool on)
{
    m_history.setAutoOpen(on ? path : QString());
    emit recentChanged();
}

void PresetsController::forget(const QString &path)
{
    m_history.forget(path);
    emit recentChanged();
}

QVariantList PresetsController::missingFiles(const QString &path) const
{
    Project project;
    QString error;
    QVariantList list;
    if (!PresetFiles::load(path, &project, &error))
        return list;
    for (const MissingFile &missing : MissingMedia::find(project)) {
        list.append(QVariantMap{{QStringLiteral("inputName"), missing.inputName},
                                {QStringLiteral("file"), missing.file}});
    }
    return list;
}

QString PresetsController::suggestedPath(const QString &folder, const QString &name) const
{
    return PresetFiles::suggestedPath(folder.isEmpty() ? defaultFolder() : folder, name);
}

bool PresetsController::exists(const QString &path) const
{
    return QFileInfo::exists(path);
}

QString PresetsController::localPath(const QUrl &url) const
{
    return url.isLocalFile() ? url.toLocalFile() : url.toString();
}

bool PresetsController::write(const QString &path, const Project &project, SaveOrigin origin)
{
    QString error;
    if (!PresetFiles::save(path, project, &error)) {
        emit failed(error);
        return false;
    }
    setCurrentPath(path);
    m_history.touch(path);
    emit recentChanged();
    emit saved(path, origin == SaveOrigin::Autosave);
    return true;
}

void PresetsController::setCurrentPath(const QString &path)
{
    if (m_currentPath == path)
        return;
    m_currentPath = path;
    emit currentPathChanged();
}

void PresetsController::autosaveNow()
{
    if (autosave() && !m_currentPath.isEmpty())
        write(m_currentPath, m_hooks.snapshot(), SaveOrigin::Autosave);
}

} // namespace take
