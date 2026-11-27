#include "FileDropController.h"

#include "DroppedFiles.h"
#include "InputId.h"
#include "InputsController.h"
#include "Logging.h"

#include <QFileInfo>

namespace fourclip {

namespace {

const QString NameKey = QStringLiteral("name");
const QString GroupsKey = QStringLiteral("groups");
const QString SettingsKey = QStringLiteral("settings");
const QString SourceLabelKey = QStringLiteral("sourceLabel");
const QString FileKey = QStringLiteral("file");

} // namespace

FileDropController::FileDropController(InputsController *library, QObject *parent)
    : QObject(parent)
    , m_library(library)
{
    Q_ASSERT(library);
}

// Endereço que não é arquivo local (link de site arrastado do navegador) fica de fora pelo texto.
DroppedFiles FileDropController::resolve(const QList<QUrl> &urls)
{
    QStringList paths;
    QStringList notFiles;
    for (const QUrl &url : urls)
        (url.isLocalFile() ? paths : notFiles).append(url.isLocalFile() ? url.toLocalFile() : url.toDisplayString());
    DroppedFiles files = DroppedFiles::fromPaths(paths);
    files.skipped.append(notFiles);
    return files;
}

QVariantMap FileDropController::preview(const QList<QUrl> &urls) const
{
    const DroppedFiles files = resolve(urls);
    return {{QStringLiteral("accepted"), int(files.accepted.size())},
            {QStringLiteral("skipped"), int(files.skipped.size())}};
}

QList<int> FileDropController::addFiles(const QList<QUrl> &urls, const QString &group)
{
    if (!m_library)
        return {};
    const DroppedFiles files = resolve(urls);
    QList<int> added;
    QStringList failed;
    for (const DroppedFile &file : files.accepted) {
        const int id = m_library->add(draftFor(file.path, file.kind, group));
        if (id == NoInput)
            failed.append(QFileInfo(file.path).fileName()); // PDF que não abre, arquivo sumido...
        else
            added.append(id);
    }
    qCInfo(lcSwitcher) << "Arquivos soltos:" << added.size() << "inputs," << files.skipped.size() + failed.size()
                       << "de fora";
    reportSkipped(files.skipped, failed);
    return added;
}

// Rascunho igual ao do diálogo depois de escolher o arquivo: nome padrão trocado pelo do arquivo.
QVariantMap FileDropController::draftFor(const QString &path, int kind, const QString &group) const
{
    QVariantMap draft = m_library->newDraft(kind);
    const QFileInfo info(path);
    draft.insert(NameKey, info.completeBaseName().isEmpty() ? info.fileName() : info.completeBaseName());
    draft.insert(GroupsKey, group.isEmpty() ? QStringList() : QStringList{group});
    QVariantMap settings = draft.value(SettingsKey).toMap();
    settings.insert(FileKey, path);
    draft.insert(SettingsKey, settings);
    draft.insert(SourceLabelKey, info.fileName());
    return draft;
}

void FileDropController::reportSkipped(const QStringList &skipped, const QStringList &failed)
{
    const QString separator = QStringLiteral(", ");
    QStringList parts;
    if (!skipped.isEmpty())
        parts.append(tr("Ficaram de fora (tipo que o 4clip não abre): %1").arg(skipped.join(separator)));
    if (!failed.isEmpty())
        parts.append(tr("Não abriram: %1").arg(failed.join(separator)));
    if (!parts.isEmpty())
        emit notice(parts.join(QStringLiteral(" · ")));
}

} // namespace fourclip
