#include "ScriptUpdateInstaller.h"

#include "Logging.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>

#include <utility>

namespace fourclip {

namespace {

const QLatin1StringView LogName {"install.log"};

} // namespace

ScriptUpdateInstaller::ScriptUpdateInstaller(UpdateInstallPlan plan, QString workFolder)
    : m_plan(std::move(plan))
    , m_workFolder(std::move(workFolder))
{
}

bool ScriptUpdateInstaller::start(const QString &packagePath, AfterInstall after)
{
    if (m_plan.block != Block::None)
        return false;
    const QString script = copyScript();
    if (script.isEmpty())
        return false;
    const QStringList args = arguments(script, packagePath, after);
    qCInfo(lcUpdates) << "Instalando a atualização ao fechar:" << m_plan.program << args;
    return QProcess::startDetached(m_plan.program, args, m_workFolder);
}

QStringList ScriptUpdateInstaller::arguments(const QString &scriptPath, const QString &packagePath,
                                             AfterInstall after) const
{
    const QString relaunch = after == AfterInstall::Relaunch ? QStringLiteral("1") : QStringLiteral("0");
    return m_plan.programArguments
        + QStringList {QDir::toNativeSeparators(scriptPath),
                       QString::number(QCoreApplication::applicationPid()),
                       QDir::toNativeSeparators(packagePath),
                       QDir::toNativeSeparators(m_plan.target),
                       relaunch,
                       QDir::toNativeSeparators(QDir(m_workFolder).filePath(LogName))};
}

QString ScriptUpdateInstaller::copyScript() const
{
    QDir().mkpath(m_workFolder);
    const QString path = QDir(m_workFolder).filePath(QFileInfo(m_plan.scriptResource).fileName());
    QFile::remove(path);
    if (!QFile::copy(m_plan.scriptResource, path)) {
        qCWarning(lcUpdates) << "Não deu para copiar o auxiliar de instalação para" << path;
        return {};
    }
    QFile::setPermissions(path, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    return path;
}

} // namespace fourclip
