#include "ScriptUpdateInstaller.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;

namespace {

[[maybe_unused]] qint64 finishedProcessId()
{
    QProcess process;
    qint64 pid = 0;
    QObject::connect(&process, &QProcess::started, [&] { pid = process.processId(); });
#ifdef Q_OS_WIN
    process.start(QStringLiteral("cmd.exe"), {QStringLiteral("/c"), QStringLiteral("exit")});
#else
    process.start(QStringLiteral("/bin/sh"), {QStringLiteral("-c"), QStringLiteral("exit 0")});
#endif
    process.waitForFinished();
    return pid;
}

[[maybe_unused]] bool writeFile(const QString &path, const QByteArray &content)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(content) == content.size();
}

[[maybe_unused]] QByteArray readFile(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

[[maybe_unused]] int run(const QString &program, const QStringList &args)
{
    QProcess process;
    process.setProcessChannelMode(QProcess::ForwardedChannels);
    process.start(program, args);
    if (!process.waitForFinished(120000))
        return -1;
    return process.exitStatus() == QProcess::NormalExit ? process.exitCode() : -1;
}

} // namespace

// Os auxiliares que trocam o 4clip depois que ele fecha (resources/update), de verdade, num
// 4clip de mentira: o novo entra, o pacote some; se o pacote não serve, o antigo fica.
class TestUpdateScripts : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir m_dir;

    QString path(const QString &name) const { return m_dir.filePath(name); }

    // Os argumentos que o 4clip passaria, com um processo já encerrado no lugar do 4clip.
    QStringList arguments(const UpdateInstallPlan &plan, const QString &package) const
    {
        const QString script = path(QFileInfo(plan.scriptResource).fileName());
        QFile::remove(script);
        if (!QFile::copy(plan.scriptResource, script))
            return {};
        QStringList args = ScriptUpdateInstaller(plan, m_dir.path())
                               .arguments(script, package, UpdateInstaller::AfterInstall::StayClosed);
        args[plan.programArguments.size() + 1] = QString::number(finishedProcessId());
        return args;
    }

#ifdef Q_OS_MACOS
    // 4clip.app mínimo, assinado ad-hoc como o do pacote, dentro de um DMG.
    QString makeDmg(const QString &name, const QByteArray &version, bool withApp)
    {
        const QString folder = path(name + QStringLiteral("-src"));
        if (withApp) {
            const QString app = folder + QStringLiteral("/4clip.app/Contents");
            writeFile(app + QStringLiteral("/MacOS/4clip"), QByteArrayLiteral("#!/bin/sh\nexit 0\n"));
            QFile::setPermissions(app + QStringLiteral("/MacOS/4clip"), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
            writeFile(app + QStringLiteral("/Info.plist"),
                      QByteArrayLiteral("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<plist version=\"1.0\"><dict>"
                                        "<key>CFBundleExecutable</key><string>4clip</string>"
                                        "<key>CFBundleIdentifier</key><string>io.fourclip.studio.test</string></dict></plist>\n"));
            writeFile(app + QStringLiteral("/Resources/version.txt"), version);
            if (run(QStringLiteral("codesign"), {QStringLiteral("--force"), QStringLiteral("--deep"), QStringLiteral("--sign"),
                                                 QStringLiteral("-"), folder + QStringLiteral("/4clip.app")}) != 0)
                return {};
        } else {
            writeFile(folder + QStringLiteral("/LEIA.txt"), version);
        }
        const QString dmg = path(name + QStringLiteral(".dmg"));
        const int created = run(QStringLiteral("hdiutil"), {QStringLiteral("create"), QStringLiteral("-quiet"), QStringLiteral("-ov"),
                                                            QStringLiteral("-volname"), QStringLiteral("4clip"),
                                                            QStringLiteral("-srcfolder"), folder, QStringLiteral("-format"),
                                                            QStringLiteral("UDZO"), dmg});
        return created == 0 ? dmg : QString();
    }

    UpdateInstallPlan macPlan(const QString &target) const
    {
        UpdateInstallPlan plan;
        plan.block = UpdateInstaller::Block::None;
        plan.target = target;
        plan.scriptResource = QStringLiteral(":/update/install-macos.sh");
        plan.program = QStringLiteral("/bin/sh");
        return plan;
    }
#endif

private slots:
    void macReplacesTheAppFromTheDmg()
    {
#ifndef Q_OS_MACOS
        QSKIP("auxiliar do macOS");
#else
        const QString target = path(QStringLiteral("Applications/4clip.app"));
        QVERIFY(writeFile(target + QStringLiteral("/Contents/Resources/version.txt"), "antiga"));
        const QString dmg = makeDmg(QStringLiteral("nova"), "nova", true);
        QVERIFY(!dmg.isEmpty());
        const UpdateInstallPlan plan = macPlan(target);
        QCOMPARE(run(plan.program, arguments(plan, dmg)), 0);
        QCOMPARE(readFile(target + QStringLiteral("/Contents/Resources/version.txt")), QByteArray("nova"));
        QVERIFY(!QFile::exists(target + QStringLiteral(".old-update")));
        QVERIFY(!QFile::exists(dmg));
#endif
    }

    void macKeepsTheOldAppWhenTheDmgIsWrong()
    {
#ifndef Q_OS_MACOS
        QSKIP("auxiliar do macOS");
#else
        const QString target = path(QStringLiteral("Applications2/4clip.app"));
        QVERIFY(writeFile(target + QStringLiteral("/Contents/Resources/version.txt"), "antiga"));
        const QString dmg = makeDmg(QStringLiteral("sem-app"), "nada", false);
        QVERIFY(!dmg.isEmpty());
        const UpdateInstallPlan plan = macPlan(target);
        QCOMPARE(run(plan.program, arguments(plan, dmg)), 1);
        QCOMPARE(readFile(target + QStringLiteral("/Contents/Resources/version.txt")), QByteArray("antiga"));
        QVERIFY(QFile::exists(dmg));
#endif
    }

    void windowsReplacesTheFolderFromTheZip()
    {
#ifndef Q_OS_WIN
        QSKIP("auxiliar do Windows");
#else
        const QString target = path(QStringLiteral("Programas/4clip"));
        QVERIFY(writeFile(target + QStringLiteral("/4clip.exe"), "antiga"));
        QVERIFY(writeFile(path(QStringLiteral("zip-src/4clip/4clip.exe")), "nova"));
        QVERIFY(writeFile(path(QStringLiteral("zip-src/4clip/core/x.dll")), "dll"));
        const QString zip = path(QStringLiteral("4clip-Windows-x64.zip"));
        // Como o tools/package-windows.ps1: a pasta 4clip\ na raiz do zip.
        const QString compress = QStringLiteral("Add-Type -AssemblyName System.IO.Compression.FileSystem; "
                                                "[System.IO.Compression.ZipFile]::CreateFromDirectory('%1', '%2', "
                                                "[System.IO.Compression.CompressionLevel]::Optimal, $true)")
                                     .arg(QDir::toNativeSeparators(path(QStringLiteral("zip-src/4clip"))), QDir::toNativeSeparators(zip));
        QCOMPARE(run(QStringLiteral("powershell.exe"), {QStringLiteral("-NoProfile"), QStringLiteral("-Command"), compress}), 0);

        UpdateInstallPlan plan;
        plan.block = UpdateInstaller::Block::None;
        plan.target = target;
        plan.scriptResource = QStringLiteral(":/update/install-windows.ps1");
        plan.program = QStringLiteral("powershell.exe");
        plan.programArguments = {QStringLiteral("-NoProfile"), QStringLiteral("-NonInteractive"), QStringLiteral("-ExecutionPolicy"),
                                 QStringLiteral("Bypass"), QStringLiteral("-File")};
        const int result = run(plan.program, arguments(plan, zip));
        if (result != 0)
            qWarning().noquote() << QString::fromUtf8(readFile(path(QStringLiteral("install.log"))));
        QCOMPARE(result, 0);
        QCOMPARE(readFile(target + QStringLiteral("/4clip.exe")), QByteArray("nova"));
        QCOMPARE(readFile(target + QStringLiteral("/core/x.dll")), QByteArray("dll"));
        QVERIFY(!QFile::exists(target + QStringLiteral(".old-update")));
        QVERIFY(!QFile::exists(target + QStringLiteral(".new-update")));
        QVERIFY(!QFile::exists(zip));
#endif
    }

    void argumentsFollowTheScriptContract()
    {
        UpdateInstallPlan plan;
        plan.target = QStringLiteral("/Applications/4clip.app");
        plan.program = QStringLiteral("/bin/sh");
        plan.programArguments = {QStringLiteral("-x")};
        const QStringList args = ScriptUpdateInstaller(plan, QStringLiteral("/tmp/w"))
                                     .arguments(QStringLiteral("/tmp/w/s.sh"), QStringLiteral("/tmp/p.dmg"),
                                                UpdateInstaller::AfterInstall::Relaunch);
        QCOMPARE(args.size(), 7);
        QCOMPARE(args.at(0), QStringLiteral("-x"));
        QCOMPARE(args.at(2), QString::number(QCoreApplication::applicationPid()));
        QCOMPARE(args.at(4), QDir::toNativeSeparators(plan.target));
        QCOMPARE(args.at(5), QStringLiteral("1"));
        QVERIFY(args.at(6).endsWith(QStringLiteral("install.log")));
    }

    void blockedPlanStartsNothing()
    {
        UpdateInstallPlan plan;
        plan.block = UpdateInstaller::Block::NoPermission;
        ScriptUpdateInstaller installer(plan, m_dir.path());
        QVERIFY(!installer.start(QStringLiteral("x"), UpdateInstaller::AfterInstall::StayClosed));
    }
};

QTEST_GUILESS_MAIN(TestUpdateScripts)
#include "tst_updatescripts.moc"
