#include "MissingMediaController.h"

#include "InputModel.h"
#include "Logging.h"
#include "MediaPaths.h"
#include "OnAirSourceUpdates.h"
#include "PresetFiles.h"
#include "PresetsController.h"

#include <QDir>
#include <QFileInfo>

#include <utility>

namespace fourclip {

namespace {

const QString StatusKey = QStringLiteral("status");

bool isAccepted(MediaRelocation::Match match)
{
    return match == MediaRelocation::Match::Same || match == MediaRelocation::Match::OtherName;
}

QString localFile(const QUrl &url)
{
    return url.isLocalFile() ? url.toLocalFile() : url.toString();
}

} // namespace

MissingMediaController::MissingMediaController(Parts parts, QObject *parent)
    : QObject(parent)
    , m_inputs(parts.inputs)
    , m_sources(new OnAirSourceUpdates({parts.engine, parts.inputs, parts.switcher, parts.overlays}, this))
    , m_presets(parts.presets)
    , m_mediaFolder(std::move(parts.mediaFolder))
{
    Q_ASSERT(m_inputs && m_presets && m_mediaFolder);
}

QVariantMap MissingMediaController::locateInPreset(const QString &presetPath, const QString &missingFile,
                                                   const QUrl &chosen)
{
    const Relocation relocation{missingFile, localFile(chosen)};
    const auto match = MediaRelocation::compare(relocation.from, relocation.to);
    if (!isAccepted(match))
        return refusal(match);
    Project project;
    QString error;
    if (!PresetFiles::load(presetPath, &project, &error))
        return failure(error);
    if (!MediaPaths::filesOf(project.inputs).contains(relocation.from))
        return notUsed();
    const QList<Relocation> relocations = MediaRelocation::plan(project.inputs, relocation);
    if (!PresetFiles::relocate(presetPath, relocations, &error))
        return failure(error);
    const int waiting = presetPath == m_presets->currentPath() ? applyToOpenProject(relocations) : 0;
    m_presets->refresh();
    qCInfo(lcSwitcher) << "Localizado no preset" << presetPath << relocation.to << "e mais" << relocations.size() - 1;
    return success(match, relocations, waiting);
}

QVariantMap MissingMediaController::locateInProject(const QString &missingFile, const QUrl &chosen)
{
    const Relocation relocation{missingFile, localFile(chosen)};
    const auto match = MediaRelocation::compare(relocation.from, relocation.to);
    if (!isAccepted(match))
        return refusal(match);
    if (!MediaPaths::filesOf(m_inputs->inputs()).contains(relocation.from))
        return notUsed();
    const QList<Relocation> relocations = MediaRelocation::plan(m_inputs->inputs(), relocation);
    const int waiting = applyToOpenProject(relocations);
    qCInfo(lcSwitcher) << "Localizado no projeto aberto:" << relocation.to << "e mais" << relocations.size() - 1;
    return success(match, relocations, waiting);
}

QVariantList MissingMediaController::missingOf(int inputId) const
{
    QVariantList list;
    const Input *input = m_inputs->find(inputId);
    if (!input)
        return list;
    for (const QString &file : MediaPaths::filesOf(*input)) {
        const QFileInfo info(file);
        if (info.exists())
            continue;
        list.append(QVariantMap{{QStringLiteral("file"), file},
                                {QStringLiteral("fileName"), info.fileName()},
                                {QStringLiteral("folder"), info.path()}});
    }
    return list;
}

QUrl MissingMediaController::startFolder(const QString &presetPath) const
{
    const QString media = m_mediaFolder();
    if (!media.isEmpty() && QFileInfo(media).isDir())
        return QUrl::fromLocalFile(media);
    const QString folder = presetPath.isEmpty() ? QDir::homePath() : QFileInfo(presetPath).absolutePath();
    return QUrl::fromLocalFile(folder);
}

QVariantMap MissingMediaController::refusal(MediaRelocation::Match match)
{
    return {{StatusKey, match == MediaRelocation::Match::OtherType ? QStringLiteral("otherType")
                                                                    : QStringLiteral("missing")}};
}

QVariantMap MissingMediaController::failure(const QString &error)
{
    emit failed(error);
    return {{StatusKey, QStringLiteral("failed")}};
}

QVariantMap MissingMediaController::notUsed()
{
    return {{StatusKey, QStringLiteral("notUsed")}};
}

QVariantMap MissingMediaController::success(MediaRelocation::Match match, const QList<Relocation> &relocations,
                                            int waiting)
{
    return {{StatusKey, match == MediaRelocation::Match::Same ? QStringLiteral("found") : QStringLiteral("otherName")},
            {QStringLiteral("file"), relocations.first().to},
            {QStringLiteral("others"), int(relocations.size()) - 1},
            {QStringLiteral("waiting"), waiting}};
}

// Troca nos inputs abertos e recria a fonte de cada um que mudou (como editar o arquivo no
// painel de propriedades); a de um input no ar, só quando ele sair do ar.
int MissingMediaController::applyToOpenProject(const QList<Relocation> &relocations)
{
    QList<Input> inputs = m_inputs->inputs();
    const QList<InputId> changed = MediaRelocation::apply(inputs, relocations);
    int waiting = 0;
    for (const Input &input : std::as_const(inputs)) {
        if (!changed.contains(input.id))
            continue;
        m_inputs->replace(input);
        if (!m_sources->update(input.id))
            ++waiting;
    }
    return waiting;
}

} // namespace fourclip
