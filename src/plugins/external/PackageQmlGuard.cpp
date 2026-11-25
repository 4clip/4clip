#include "PackageQmlGuard.h"

#include "ExternalLogging.h"
#include "PackageQml.h"

#include <QDir>
#include <QFileInfo>
#include <QRandomGenerator>

#include <utility>

namespace fourclip {

namespace {

// Caminho real (a pasta dos pacotes pode passar por um link, como /var → /private/var). Arquivo
// que ainda não existe (um qmldir pedido): a parte que existe vira real e o resto vem igual.
QString realPath(const QString &path)
{
    QString existing = QDir::cleanPath(path);
    QString rest;
    while (!QFileInfo::exists(existing) && existing.contains(QLatin1Char('/'))) {
        const qsizetype slash = existing.lastIndexOf(QLatin1Char('/'));
        rest.prepend(existing.mid(slash));
        existing.truncate(slash);
    }
    const QString canonical = QFileInfo(existing).canonicalFilePath();
    return (canonical.isEmpty() ? existing : canonical) + rest;
}

} // namespace

PackageQmlGuard::PackageQmlGuard(QString packagesRoot)
    : m_root(std::move(packagesRoot))
    , m_missingQmldir(QStringLiteral("qmldir-%1").arg(QRandomGenerator::system()->generate64(), 16, 16, QLatin1Char('0')))
{
}

// Na mesma pasta, um nome que não existe: a pasta continua valendo como import sem qmldir (só os
// .qml dela), como o Qt faz quando não há qmldir. Vazio faria o Qt recusar a pasta inteira.
QUrl PackageQmlGuard::withoutQmldir(const QUrl &url) const
{
    QUrl missing = url;
    const QString path = url.path();
    missing.setPath(path.left(path.lastIndexOf(QLatin1Char('/')) + 1) + m_missingQmldir);
    return missing;
}

QUrl PackageQmlGuard::intercept(const QUrl &url, DataType type)
{
    if (!url.isLocalFile() || !isInsidePackages(url.toLocalFile()))
        return url;
    if (type == QmldirFile)
        return withoutQmldir(url);
    if (type != QmlFile && type != JavaScriptFile)
        return url;
    const QString folder = packageFolderOf(url.toLocalFile());
    const QString problem = folder.isEmpty() ? QStringLiteral("fora da pasta qml/") : PackageQml(folder).problem();
    if (problem.isEmpty())
        return url;
    qCWarning(lcPluginsExternal) << "QML de pacote recusado:" << url.toLocalFile() << problem;
    return {};
}

// Sem diferença de maiúsculas: o disco do Mac não diferencia, e o caminho vem do 4clip.
bool PackageQmlGuard::isInsidePackages(const QString &path) const
{
    return realPath(path).startsWith(realPath(m_root) + QLatin1Char('/'), Qt::CaseInsensitive);
}

// A primeira qml/ depois da pasta dos pacotes (<pacotes>/<id>/<versão>/qml/…).
QString PackageQmlGuard::packageFolderOf(const QString &path) const
{
    const QString root = realPath(m_root);
    const QString clean = realPath(path);
    const qsizetype at = clean.indexOf(QLatin1Char('/') + PackageQml::Folder + QLatin1Char('/'), root.size());
    return at < 0 ? QString() : clean.left(at);
}

} // namespace fourclip
