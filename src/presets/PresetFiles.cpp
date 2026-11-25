#include "PresetFiles.h"

#include "MediaPackPlan.h"
#include "MediaPaths.h"
#include "MissingMedia.h"
#include "ProjectSerializer.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>

namespace fourclip {
namespace PresetFiles {

namespace {

const QString FileKey = QStringLiteral("file");
const QString DetailKey = QStringLiteral("detail");

// Q_DECLARE_TR_FUNCTIONS fixa o contexto: o lupdate grava o mesmo que o Text::tr() procura.
struct Text
{
    Q_DECLARE_TR_FUNCTIONS(PresetFiles)
};

// Nome de arquivo sem caracteres que algum sistema recusa.
QString safeFileName(const QString &name)
{
    static const QRegularExpression forbidden(QStringLiteral("[\\\\/:*?\"<>|]"));
    const QString cleaned = QString(name).replace(forbidden, QStringLiteral(" ")).simplified();
    return cleaned.isEmpty() ? Text::tr("Preset") : cleaned;
}

QString folderOf(const QString &path)
{
    return QFileInfo(path).absolutePath();
}

// Como o caminho vai para o .4clip: relativo só para as mídias empacotadas (pasta
// "… - mídias" ao lado do .4clip), que viajam junto com ele; o resto, absoluto, para o .4clip
// continuar valendo se for copiado sozinho para outra pasta deste computador.
QString storedPath(const QString &file, const QString &folder)
{
    return MediaPackPlan::isPackedMedia(file, folder) ? MediaPaths::relativeTo(file, folder) : file;
}

bool writeAtomically(const QString &path, const QByteArray &bytes, QString *error)
{
    QDir().mkpath(folderOf(path));
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) < 0 || !file.commit()) {
        *error = Text::tr("Não foi possível salvar o preset em %1 (%2).").arg(path, file.errorString());
        return false;
    }
    return true;
}

bool readAll(const QString &path, QByteArray *bytes, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        *error = Text::tr("Não foi possível abrir %1 (%2).").arg(QFileInfo(path).fileName(), file.errorString());
        return false;
    }
    *bytes = file.readAll();
    return true;
}

// Um input do JSON: troca os caminhos das configurações e, se o arquivo principal mudou de
// nome, o detalhe da grade.
bool relocateInput(QJsonObject &input, const QString &folder, const MediaPaths::PathMap &map)
{
    QVariantMap settings = input.value(QStringLiteral("settings")).toObject().toVariantMap();
    const QString before = MediaPaths::resolve(settings.value(FileKey).toString(), folder);
    if (!MediaPaths::mapFiles(settings, map))
        return false;
    input.insert(QStringLiteral("settings"), QJsonObject::fromVariantMap(settings));
    const QString after = MediaPaths::resolve(settings.value(FileKey).toString(), folder);
    if (input.contains(DetailKey))
        input.insert(DetailKey, MediaRelocation::renamedDetail(input.value(DetailKey).toString(), before, after));
    return true;
}

// Troca os caminhos nas configurações de cada input do JSON. O que está gravado pode ser
// relativo: compara já resolvido e grava de volta como save() gravaria.
bool relocateInputs(QJsonObject &root, const QString &folder, const QList<Relocation> &relocations)
{
    const MediaPaths::PathMap moved = MediaRelocation::pathMap(relocations);
    const auto map = [&](const QString &stored) {
        const QString absolute = MediaPaths::resolve(stored, folder);
        const QString target = moved(absolute);
        return target == absolute ? stored : storedPath(target, folder);
    };
    QJsonArray inputs = root.value(QStringLiteral("inputs")).toArray();
    bool changed = false;
    for (QJsonValueRef value : inputs) {
        QJsonObject input = value.toObject();
        if (!relocateInput(input, folder, map))
            continue;
        value = input;
        changed = true;
    }
    root.insert(QStringLiteral("inputs"), inputs);
    return changed;
}

} // namespace

bool save(const QString &path, const Project &project, QString *error)
{
    Project stored = project;
    const QString folder = folderOf(path);
    MediaPaths::mapFiles(stored, [&folder](const QString &file) { return storedPath(file, folder); });
    return writeAtomically(path, ProjectSerializer::toJson(stored), error);
}

bool load(const QString &path, Project *project, QString *error, QStringList *warnings)
{
    QByteArray bytes;
    if (!readAll(path, &bytes, error) || !ProjectSerializer::fromJson(bytes, project, error, warnings))
        return false;
    const QString folder = folderOf(path);
    MediaPaths::mapFiles(*project, [&folder](const QString &file) { return MediaPaths::resolve(file, folder); });
    return true;
}

bool relocate(const QString &path, const QList<Relocation> &relocations, QString *error)
{
    QByteArray bytes;
    if (!readAll(path, &bytes, error))
        return false;
    QJsonObject root = QJsonDocument::fromJson(bytes).object();
    if (!ProjectSerializer::formatVersion(root)) {
        *error = Text::tr("Este arquivo não é um preset do 4clip.");
        return false;
    }
    if (!relocateInputs(root, folderOf(path), relocations))
        return true;
    return writeAtomically(path, QJsonDocument(root).toJson(QJsonDocument::Indented), error);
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
    summary.missingFiles = int(MissingMedia::find(project).size() + MissingMedia::missingIn(project.transitions).size());
    return summary;
}

// Quem já tinha presets em Documentos/Airo (0.1.x, antes do 4clip) e ainda não tem a pasta nova
// continua salvando onde estão os presets dele.
QString defaultFolder()
{
    const QString documents = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    const QString current = documents + QStringLiteral("/4clip");
    const QString legacy = documents + QStringLiteral("/Airo");
    return !QFileInfo::exists(current) && QFileInfo(legacy).isDir() ? legacy : current;
}

QString suggestedPath(const QString &folder, const QString &name)
{
    return QStringLiteral("%1/%2.%3").arg(folder, safeFileName(name), QLatin1String(Extension));
}

} // namespace PresetFiles
} // namespace fourclip
