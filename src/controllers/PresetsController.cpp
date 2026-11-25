#include "PresetsController.h"

#include "Logging.h"
#include "MediaPaths.h"
#include "MissingMedia.h"
#include "PresetFiles.h"
#include "ProjectTemplates.h"
#include "TemplatePluginSlot.h"
#include "TrainingMode.h"

#include <QFileInfo>
#include <QLocale>
#include <QUrl>

#include <algorithm>
#include <utility>

namespace fourclip {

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
    connect(this, &PresetsController::recentChanged, this, &PresetsController::startupPresetChanged);
    connect(this, &PresetsController::currentPathChanged, this, &PresetsController::startupPresetChanged);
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
                                {QStringLiteral("tags"), model.tags},
                                {QStringLiteral("section"), ProjectTemplates::sectionKey(model.section)}});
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

void PresetsController::includePart(const QString &name)
{
    QStringList names = m_parts.names();
    if (!names.contains(name))
        names.append(name);
    setPresetParts(PresetParts::fromNames(names));
}

void PresetsController::setPresetParts(const PresetParts &parts)
{
    if (m_parts == parts)
        return;
    m_parts = parts;
    emit partsChanged();
}

bool PresetsController::openAtStartup()
{
    const QString path = validAutoOpen();
    return !path.isEmpty() && openPreset(path);
}

void PresetsController::setTrainingMode(TrainingMode *training)
{
    m_training = training;
}

bool PresetsController::save()
{
    if (refusedByTraining(m_training))
        return false;
    return !m_currentPath.isEmpty() && write(m_currentPath, snapshot());
}

bool PresetsController::saveAs(const QString &path, const QString &name, const QString &description)
{
    return saveTo({path, name, description, m_parts});
}

bool PresetsController::saveAs(const QString &path, const QString &name, const QString &description,
                               const QStringList &parts)
{
    return saveTo({path, name, description, PresetParts::fromNames(parts)});
}

// As partes escolhidas só passam a valer para o preset aberto depois que o arquivo foi gravado.
bool PresetsController::saveTo(const PresetSaveTarget &target)
{
    if (refusedByTraining(m_training))
        return false;
    if (m_beforeSaveAs)
        m_beforeSaveAs();
    Project project = m_hooks.snapshot();
    project.name = target.name.trimmed().isEmpty() ? project.name : target.name.trimmed();
    project.description = target.description.trimmed();
    project.parts = target.parts;
    if (!write(target.path, project))
        return false;
    setPresetParts(target.parts);
    m_hooks.rename(project.name, project.description);
    return true;
}

bool PresetsController::saveAsPacked(const PresetSaveTarget &target, const QHash<QString, QString> &packed)
{
    const QHash<QString, QString> before = m_packed;
    const QString beforePath = m_packedPath;
    if (m_packedPath != target.path)
        m_packed.clear();
    m_packed.insert(packed);
    m_packedPath = target.path;
    if (saveTo(target))
        return true;
    m_packed = before;
    m_packedPath = beforePath;
    return false;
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
    emit aboutToReplace();
    forgetPacked();
    m_hooks.open(project);
    setPresetParts(project.parts);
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
    emit aboutToReplace();
    forgetPacked();
    Project project = ProjectTemplates::create(key);
    TemplatePluginSlots::apply(project, ProjectTemplates::pluginSlots(key), m_hooks.pluginActive);
    m_hooks.open(project);
    setPresetParts(project.parts);
    setCurrentPath({});
}

// As mídias empacotadas e as partes do preset continuam valendo: elas só se aplicam ao .4clip, e o
// projeto de treino não tem arquivo (o que volta depois dele vem do App, que não sabe as partes).
void PresetsController::reopen(const Project &project, const QString &path)
{
    m_hooks.open(project);
    setCurrentPath(path);
}

void PresetsController::setAutoOpen(const QString &path, bool on)
{
    m_history.setAutoOpen(on ? path : QString());
    emit recentChanged();
}

QVariantMap PresetsController::startupPreset() const
{
    const QString marked = m_history.autoOpen();
    const QString valid = validAutoOpen();
    const QString path = valid.isEmpty() ? lastPresetPath() : valid;
    const bool markGone = !marked.isEmpty() && valid.isEmpty();
    return {{QStringLiteral("on"), !valid.isEmpty()},
            {QStringLiteral("path"), path},
            {QStringLiteral("name"), presetName(path)},
            {QStringLiteral("missingName"), markGone ? presetName(marked) : QString()}};
}

void PresetsController::setOpenLastAtStartup(bool on)
{
    if (!on) {
        setAutoOpen({}, false);
        return;
    }
    // Uma marca num arquivo que sumiu não vale: dá lugar ao último preset.
    const QString path = lastPresetPath();
    if (!path.isEmpty() && validAutoOpen().isEmpty())
        setAutoOpen(path, true);
}

// A marca de abrir ao iniciar, se o arquivo ainda existe.
QString PresetsController::validAutoOpen() const
{
    const QString path = m_history.autoOpen();
    return !path.isEmpty() && QFileInfo::exists(path) ? path : QString();
}

QString PresetsController::presetName(const QString &path)
{
    if (path.isEmpty())
        return {};
    const std::optional<PresetSummary> summary = PresetFiles::summarize(path);
    return summary && !summary->name.isEmpty() ? summary->name : QFileInfo(path).completeBaseName();
}

// O aberto agora, se já foi salvo; senão o mais recente que ainda existe.
QString PresetsController::lastPresetPath() const
{
    if (!m_currentPath.isEmpty())
        return m_currentPath;
    for (const QString &path : m_history.recent()) {
        if (QFileInfo::exists(path))
            return path;
    }
    return {};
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
        const auto row = std::find_if(project.inputs.cbegin(), project.inputs.cend(),
                                      [&missing](const Input &input) { return input.id == missing.input; });
        const QFileInfo file(missing.file);
        list.append(QVariantMap{{QStringLiteral("inputName"), missing.inputName},
                                {QStringLiteral("number"), int(row - project.inputs.cbegin()) + 1},
                                {QStringLiteral("file"), missing.file},
                                {QStringLiteral("fileName"), file.fileName()},
                                {QStringLiteral("folder"), file.path()}});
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

Project PresetsController::snapshot() const
{
    Project project = m_hooks.snapshot();
    project.parts = m_parts;
    return project;
}

bool PresetsController::write(const QString &path, const Project &project, SaveOrigin origin)
{
    Project stored = project;
    // As cópias empacotadas valem só para o .4clip que foi empacotado.
    if (path == m_packedPath)
        MediaPaths::mapFiles(stored, [this](const QString &file) { return m_packed.value(file, file); });
    QString error;
    if (!PresetFiles::save(path, stored, &error)) {
        emit failed(error);
        return false;
    }
    setCurrentPath(path);
    m_history.touch(path);
    emit recentChanged();
    emit saved(path, origin == SaveOrigin::Autosave);
    return true;
}

void PresetsController::forgetPacked()
{
    m_packed.clear();
    m_packedPath.clear();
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
    if (autosave() && !m_currentPath.isEmpty() && !inTraining(m_training))
        write(m_currentPath, snapshot(), SaveOrigin::Autosave);
}

} // namespace fourclip
