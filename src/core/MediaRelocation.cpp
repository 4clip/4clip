#include "MediaRelocation.h"

#include "MediaItem.h"
#include "MissingMedia.h"

#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QSet>

#include <optional>

namespace fourclip {
namespace MediaRelocation {

namespace {

const QString FileKey = QStringLiteral("file");

// Família de mídia: imagem, tocável (vídeo ou áudio, os dois vão no input Vídeo/áudio) ou,
// fora disso, a própria extensão (PDF dos slides).
QString familyOf(const QString &file)
{
    MediaItem::Type type;
    if (!MediaItem::typeOf(file, &type))
        return QFileInfo(file).suffix().toLower();
    return type == MediaItem::Type::Image ? QStringLiteral("image") : QStringLiteral("playable");
}

// As pastas raiz que mudaram: tira do fim os nomes de pasta que as duas têm em comum.
// /a/Culto/midias → /b/Culto/midias dá /a → /b.
Relocation changedRoots(const Relocation &chosen)
{
    QStringList from = QFileInfo(chosen.from).path().split(QLatin1Char('/'));
    QStringList to = QFileInfo(chosen.to).path().split(QLatin1Char('/'));
    while (from.size() > 1 && to.size() > 1 && from.last() == to.last()) {
        from.removeLast();
        to.removeLast();
    }
    return {from.join(QLatin1Char('/')), to.join(QLatin1Char('/'))};
}

// Nomes de arquivo que o projeto usa em mais de uma pasta (/Domingo/abertura.mp4 e
// /Quarta/abertura.mp4): para esses, "mesmo nome na pasta nova" pode ser o arquivo errado.
QSet<QString> repeatedNames(const QList<Input> &inputs)
{
    QHash<QString, QString> folderOf;
    QSet<QString> repeated;
    for (const QString &file : MediaPaths::filesOf(inputs)) {
        const QFileInfo info(file);
        const auto known = folderOf.constFind(info.fileName());
        if (known == folderOf.cend())
            folderOf.insert(info.fileName(), info.path());
        else if (*known != info.path())
            repeated.insert(info.fileName());
    }
    return repeated;
}

// Onde procurar o arquivo que falta: a mesma estrutura abaixo da raiz que mudou e, se o nome
// não se repete no projeto, o mesmo nome na pasta do escolhido.
QStringList candidatesFor(const QString &missing, const Relocation &chosen, const QSet<QString> &repeated)
{
    const Relocation roots = changedRoots(chosen);
    const QString oldRoot = roots.from + QLatin1Char('/');
    const QString name = QFileInfo(missing).fileName();
    QStringList candidates;
    if (missing.startsWith(oldRoot))
        candidates.append(roots.to + QLatin1Char('/') + missing.mid(oldRoot.size()));
    if (!repeated.contains(name))
        candidates.append(QFileInfo(chosen.to).path() + QLatin1Char('/') + name);
    return candidates;
}

std::optional<QString> firstFile(const QStringList &candidates)
{
    for (const QString &candidate : candidates) {
        if (QFileInfo(candidate).isFile())
            return QDir::cleanPath(candidate);
    }
    return std::nullopt;
}

} // namespace

Match compare(const QString &missingFile, const QString &chosen)
{
    if (!QFileInfo(chosen).isFile())
        return Match::Missing;
    if (familyOf(missingFile) != familyOf(chosen))
        return Match::OtherType;
    return QFileInfo(missingFile).fileName() == QFileInfo(chosen).fileName() ? Match::Same : Match::OtherName;
}

QList<Relocation> plan(const QList<Input> &inputs, const Relocation &chosen)
{
    QList<Relocation> relocations{chosen};
    QStringList seen{chosen.from};
    const QSet<QString> repeated = repeatedNames(inputs);
    for (const MissingFile &missing : MissingMedia::find(inputs)) {
        if (seen.contains(missing.file))
            continue;
        seen.append(missing.file);
        if (const auto found = firstFile(candidatesFor(missing.file, chosen, repeated)))
            relocations.append({missing.file, *found});
    }
    return relocations;
}

MediaPaths::PathMap pathMap(const QList<Relocation> &relocations)
{
    QHash<QString, QString> table;
    for (const Relocation &relocation : relocations)
        table.insert(relocation.from, relocation.to);
    return [table](const QString &file) { return table.value(file, file); };
}

QString renamedDetail(const QString &detail, const QString &oldFile, const QString &newFile)
{
    const QString oldName = QFileInfo(oldFile).fileName();
    const QString newName = QFileInfo(newFile).fileName();
    if (oldName.isEmpty() || oldName == newName || !detail.endsWith(QStringLiteral(" · ") + oldName))
        return detail;
    return detail.left(detail.size() - oldName.size()) + newName;
}

QList<InputId> apply(QList<Input> &inputs, const QList<Relocation> &relocations)
{
    const MediaPaths::PathMap map = pathMap(relocations);
    QList<InputId> changed;
    for (Input &input : inputs) {
        const QString before = input.settings.value(FileKey).toString();
        if (!MediaPaths::mapFiles(input, map))
            continue;
        input.detail = renamedDetail(input.detail, before, input.settings.value(FileKey).toString());
        changed.append(input.id);
    }
    return changed;
}

} // namespace MediaRelocation
} // namespace fourclip
