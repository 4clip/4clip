#include "PluginProcess.h"

#include "BridgeProtocol.h"
#include "ExternalLogging.h"

#include <QFileInfo>
#include <QProcess>

namespace fourclip {

namespace {

constexpr int ShutdownWaitMs = 1000;

const QStringList InheritedVariables = {QStringLiteral("PATH"), QStringLiteral("HOME"), QStringLiteral("TMPDIR"),
                                        QStringLiteral("LANG")};

} // namespace

PluginProcess::PluginProcess(QObject *parent)
    : QObject(parent)
    , m_process(new QProcess(this))
{
    m_process->setProcessChannelMode(QProcess::MergedChannels);
    connect(m_process, &QProcess::started, this, &PluginProcess::sendInvite);
    connect(m_process, &QProcess::readyReadStandardOutput, this,
            [this] { emit output(m_process->readAllStandardOutput()); });
    connect(m_process, &QProcess::finished, this, [this](int exitCode) { emit finished(exitCode); });
    connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            emit failedToStart(m_process->errorString());
    });
}

PluginProcess::~PluginProcess()
{
    if (!isRunning())
        return;
    m_process->disconnect(this);
    m_process->kill();
    m_process->waitForFinished(ShutdownWaitMs);
}

void PluginProcess::start(const Launch &launch)
{
    m_invite = launch.serverName.toUtf8() + '\n' + launch.token + '\n';
    m_process->setProcessEnvironment(environmentFor(launch));
    const QString folder = launch.workingDirectory.isEmpty() ? QFileInfo(launch.executable).absolutePath()
                                                             : launch.workingDirectory;
    m_process->setWorkingDirectory(folder);
    qCInfo(lcPluginsExternal) << "Iniciando plugin:" << launch.pluginId << launch.executable;
    m_process->start(launch.executable, {});
}

void PluginProcess::kill()
{
    if (isRunning())
        m_process->kill();
}

void PluginProcess::terminate()
{
    if (!isRunning())
        return;
    m_process->kill();
    m_process->waitForFinished(ShutdownWaitMs);
}

bool PluginProcess::isRunning() const
{
    return m_process->state() != QProcess::NotRunning;
}

QProcessEnvironment PluginProcess::environmentFor(const Launch &launch)
{
    const QProcessEnvironment system = QProcessEnvironment::systemEnvironment();
    QProcessEnvironment environment;
    for (const QString &name : InheritedVariables) {
        if (system.contains(name))
            environment.insert(name, system.value(name));
    }
    environment.insert(QStringLiteral("FOURCLIP_PLUGIN_ID"), launch.pluginId);
    environment.insert(QStringLiteral("FOURCLIP_PLUGIN_STORAGE"), launch.storagePath);
    if (launch.localServerPort > 0)
        environment.insert(QLatin1String(plugin::bridge::LocalServerPortVariable),
                           QString::number(launch.localServerPort));
    return environment;
}

void PluginProcess::sendInvite()
{
    m_process->write(m_invite);
    m_process->closeWriteChannel();
    m_invite.fill('\0');
    m_invite.clear();
}

} // namespace fourclip
