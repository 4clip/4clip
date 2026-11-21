#include "PackageQml.h"

#include "BridgeRules.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>

#include <utility>

namespace take {

namespace {

const QString QmlSuffix = QStringLiteral(".qml");
const QString QmlDirName = QStringLiteral("qmldir");

bool isSafeRelative(const QString &path)
{
    return !path.isEmpty() && !QDir::isAbsolutePath(path) && !path.contains(QStringLiteral(".."))
        && !path.contains(QLatin1Char(':')) && !path.contains(QLatin1Char('\\'));
}

// O que vem depois de "import": um módulo (QtQuick.Controls 2.15) ou um caminho entre aspas.
QString importTarget(const QString &line)
{
    static const QRegularExpression pattern(QStringLiteral(R"(^\.?import\s+("[^"]*"|[A-Za-z_][\w.]*))"));
    const QRegularExpressionMatch match = pattern.match(line);
    return match.hasMatch() ? match.captured(1) : QString();
}

bool isImportLine(const QString &trimmed)
{
    return trimmed.startsWith(QStringLiteral("import ")) || trimmed.startsWith(QStringLiteral(".import "));
}

} // namespace

PackageQml::PackageQml(QString packageFolder)
    : m_folder(std::move(packageFolder))
{
}

QUrl PackageQml::resolve(const QString &relativePath) const
{
    const QString path = QDir::cleanPath(relativePath);
    if (!isSafeRelative(path) || !path.startsWith(Folder + QLatin1Char('/')) || !path.endsWith(QmlSuffix))
        return {};
    const QString file = QDir(m_folder).filePath(path);
    if (!BridgeRules::isInside(QDir(m_folder).filePath(Folder), file) || !problem().isEmpty())
        return {};
    return QUrl::fromLocalFile(QFileInfo(file).canonicalFilePath());
}

QString PackageQml::problem() const
{
    if (!m_problem)
        m_problem = scan();
    return *m_problem;
}

bool PackageQml::isAllowedImport(const QString &line)
{
    const QString target = importTarget(line.trimmed());
    if (target.isEmpty())
        return false;
    if (target.startsWith(QLatin1Char('"')))
        return isSafeRelative(target.mid(1, target.size() - 2));
    return AllowedModules.contains(target);
}

QString PackageQml::scan() const
{
    const QString root = QDir(m_folder).filePath(Folder);
    if (!QFileInfo(root).isDir())
        return QStringLiteral("qml: pasta ausente");
    QDirIterator it(root, QDir::Files | QDir::Hidden | QDir::System, QDirIterator::Subdirectories);
    int count = 0;
    while (it.hasNext()) {
        const QFileInfo info(it.next());
        if (++count > MaxFiles)
            return QStringLiteral("qml: mais de %1 arquivos").arg(MaxFiles);
        if (info.fileName() == QmlDirName || info.isSymLink())
            return info.fileName();
        if (info.suffix() == QLatin1String("qml") || info.suffix() == QLatin1String("js")) {
            if (const QString problem = scanFile(info.filePath()); !problem.isEmpty())
                return problem;
        }
    }
    return {};
}

QString PackageQml::scanFile(const QString &path)
{
    QFile file(path);
    const QString name = QFileInfo(path).fileName();
    if (file.size() > MaxFileBytes || !file.open(QIODevice::ReadOnly))
        return name;
    const QStringList lines = QString::fromUtf8(file.readAll()).split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        const QString trimmed = line.trimmed();
        if (isImportLine(trimmed) && !isAllowedImport(trimmed))
            return QStringLiteral("%1: %2").arg(name, trimmed);
    }
    return {};
}

} // namespace take
