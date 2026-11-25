#include "PackageQml.h"

#include "BridgeRules.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>

#include <utility>

namespace fourclip {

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

// "import" ou ".import" seguido de qualquer espaço (tab inclusive) ou sozinho.
bool isImportStatement(const QString &statement)
{
    static const QRegularExpression pattern(QStringLiteral(R"(^\.?import(\s|$))"));
    return pattern.match(statement).hasMatch();
}

// Índice do fim de "// …" (a quebra de linha fica) ou de "/* … */" (depois do "*/").
qsizetype commentEnd(const QString &source, qsizetype at)
{
    if (source.at(at + 1) == QLatin1Char('/')) {
        const qsizetype newline = source.indexOf(QLatin1Char('\n'), at);
        return newline < 0 ? source.size() : newline;
    }
    const qsizetype close = source.indexOf(QStringLiteral("*/"), at + 2);
    return close < 0 ? source.size() : close + 2;
}

// Índice logo depois do texto entre aspas que começa em `at` ("…", '…' ou `…`, com \ escapando).
qsizetype quotedEnd(const QString &source, qsizetype at)
{
    const QChar quote = source.at(at);
    for (qsizetype i = at + 1; i < source.size(); ++i) {
        if (source.at(i) == QLatin1Char('\\'))
            ++i;
        else if (source.at(i) == quote)
            return i + 1;
    }
    return source.size();
}

bool startsComment(const QString &source, qsizetype at)
{
    return source.at(at) == QLatin1Char('/') && at + 1 < source.size()
        && (source.at(at + 1) == QLatin1Char('/') || source.at(at + 1) == QLatin1Char('*'));
}

// O código sem comentários; o que está entre aspas fica inteiro (um "/*" num caminho de import
// não esconde a linha seguinte).
QString withoutComments(const QString &source)
{
    static const QString Quotes = QStringLiteral("\"'`");
    QString code;
    qsizetype at = 0;
    while (at < source.size()) {
        qsizetype next = at + 1;
        if (startsComment(source, at)) {
            next = commentEnd(source, at);
            code += QLatin1Char(' ');
        } else {
            if (Quotes.contains(source.at(at)))
                next = quotedEnd(source, at);
            code += source.mid(at, next - at);
        }
        at = next;
    }
    return code;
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

bool PackageQml::isAllowedImport(const QString &line)
{
    const QString target = importTarget(line.trimmed());
    if (target.isEmpty())
        return false;
    if (target.startsWith(QLatin1Char('"')))
        return isSafeRelative(target.mid(1, target.size() - 2));
    return AllowedModules.contains(target);
}

QStringList PackageQml::importStatements(const QString &source)
{
    static const QRegularExpression separators(QStringLiteral("[;\n]"));
    QStringList imports;
    for (const QString &part : withoutComments(source).split(separators)) {
        const QString statement = part.trimmed();
        if (isImportStatement(statement))
            imports.append(statement);
    }
    return imports;
}

// Sem guardar o resultado: o processo do plugin pode mudar a pasta a qualquer hora. Pastas e links
// também entram na lista (QDir::AllEntries): um link de pasta nunca é seguido, é recusado.
QString PackageQml::problem() const
{
    const QString root = QDir(m_folder).filePath(Folder);
    if (!QFileInfo(root).isDir() || QFileInfo(root).isSymLink())
        return QStringLiteral("qml: pasta ausente");
    QDirIterator it(root, QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System,
                    QDirIterator::Subdirectories);
    int count = 0;
    while (it.hasNext()) {
        const QFileInfo info(it.next());
        if (++count > MaxFiles)
            return QStringLiteral("qml: mais de %1 arquivos").arg(MaxFiles);
        if (info.fileName().startsWith(QmlDirName) || info.isSymLink())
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
    for (const QString &statement : importStatements(QString::fromUtf8(file.readAll()))) {
        if (!isAllowedImport(statement))
            return QStringLiteral("%1: %2").arg(name, statement);
    }
    return {};
}

} // namespace fourclip
