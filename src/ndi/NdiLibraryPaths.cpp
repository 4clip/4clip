#include "NdiLibraryPaths.h"

#include <QDir>

namespace fourclip {

namespace {

#if defined(Q_OS_MACOS)
QString libraryFileName()
{
    return QStringLiteral("libndi.dylib");
}
#elif defined(Q_OS_WIN)
QString libraryFileName()
{
    return QStringLiteral("Processing.NDI.Lib.x64.dll");
}
#else
QString libraryFileName()
{
    return QStringLiteral("libndi.so");
}
#endif

// Variáveis oficiais do runtime, da versão mais nova para a mais antiga.
constexpr const char *RuntimeVariables[] = {"NDI_RUNTIME_DIR_V6", "NDI_RUNTIME_DIR_V5"};

} // namespace

QStringList NdiLibraryPaths::standard(const QProcessEnvironment &environment)
{
    return fromVariables(environment) + fixedPlaces();
}

// Variável vazia ou ausente não conta (não vira "/libndi.dylib").
QStringList NdiLibraryPaths::fromVariables(const QProcessEnvironment &environment)
{
    QStringList paths;
    for (const char *variable : RuntimeVariables) {
        const QString dir = environment.value(QLatin1String(variable)).trimmed();
        if (!dir.isEmpty())
            paths.append(QDir(dir).filePath(libraryFileName()));
    }
    return paths;
}

QStringList NdiLibraryPaths::fixedPlaces()
{
#if defined(Q_OS_MACOS)
    return {
        QStringLiteral("/usr/local/lib/libndi.dylib"),
        QStringLiteral("/Library/NDI SDK for Apple/lib/macOS/libndi.dylib"),
        QStringLiteral("/Applications/NDI Scan Converter.app/Contents/Frameworks/libndi.dylib"),
    };
#elif defined(Q_OS_WIN)
    return {};
#else
    return {QStringLiteral("/usr/local/lib/libndi.so"), QStringLiteral("/usr/lib/libndi.so")};
#endif
}

} // namespace fourclip
