#include "ScriptUpdateInstaller.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QStorageInfo>
#include <QTemporaryFile>

namespace fourclip {

namespace {

using Block = UpdateInstaller::Block;

// Cria e apaga um arquivo: a única pergunta confiável no Windows (ACL) e no macOS (pastas
// protegidas) sobre poder gravar ali.
bool canWriteIn(const QString &folder)
{
    QTemporaryFile probe(QDir(folder).filePath(QStringLiteral(".4clip-update-XXXXXX")));
    return probe.open();
}

Block blockFor(const QString &target)
{
    if (target.isEmpty() || !QFileInfo::exists(target))
        return Block::NotPackaged;
    if (QStorageInfo(target).isReadOnly() || target.contains(QLatin1String("/AppTranslocation/")))
        return Block::ReadOnlyLocation;
    return canWriteIn(QFileInfo(target).absolutePath()) ? Block::None : Block::NoPermission;
}

#ifndef Q_OS_WIN
UpdateInstallPlan shellPlan(const QString &target, const QString &script)
{
    UpdateInstallPlan plan;
    plan.target = target;
    plan.block = blockFor(target);
    plan.scriptResource = script;
    plan.program = QStringLiteral("/bin/sh");
    return plan;
}
#endif

} // namespace

UpdateInstallPlan systemUpdateInstallPlan()
{
#if defined(Q_OS_MACOS)
    // .../4clip.app/Contents/MacOS: o pacote é a pasta .app dois níveis acima.
    const QString bundle = QDir(QCoreApplication::applicationDirPath() + QStringLiteral("/../..")).canonicalPath();
    const bool isBundle = bundle.endsWith(QLatin1String(".app"));
    return shellPlan(isBundle ? bundle : QString(), QStringLiteral(":/update/install-macos.sh"));
#elif defined(Q_OS_WIN)
    UpdateInstallPlan plan;
    plan.target = QCoreApplication::applicationDirPath(); // a pasta 4clip do zip
    plan.block = blockFor(plan.target);
    plan.scriptResource = QStringLiteral(":/update/install-windows.ps1");
    plan.program = QStringLiteral("powershell.exe");
    plan.programArguments = {QStringLiteral("-NoProfile"), QStringLiteral("-NonInteractive"),
                             QStringLiteral("-ExecutionPolicy"), QStringLiteral("Bypass"),
                             QStringLiteral("-WindowStyle"), QStringLiteral("Hidden"), QStringLiteral("-File")};
    return plan;
#else
    // O AppImage diz onde está o arquivo; fora dele (build de desenvolvimento) não há o que trocar.
    return shellPlan(qEnvironmentVariable("APPIMAGE"), QStringLiteral(":/update/install-linux.sh"));
#endif
}

std::unique_ptr<UpdateInstaller> makeSystemUpdateInstaller(const QString &workFolder)
{
    return std::make_unique<ScriptUpdateInstaller>(systemUpdateInstallPlan(), workFolder);
}

} // namespace fourclip
