#include "ExternalPlugin.h"

#include "ExternalLogging.h"
#include "ExternalPluginStatus.h"
#include "HostBridge.h"

#include <QCoreApplication>

#include <utility>

namespace fourclip {

using State = ExternalPluginStatus::State;

ExternalPlugin::ExternalPlugin(ExternalPluginSpec spec, ExternalPluginOptions options, QObject *parent)
    : QObject(parent)
    , m_spec(std::move(spec))
    , m_options(std::move(options))
    , m_policy(m_options.clock)
    , m_status(new ExternalPluginStatus(this))
{
    m_restartTimer.setSingleShot(true);
    m_restartTimer.setInterval(m_options.restartDelayMs);
    connect(&m_restartTimer, &QTimer::timeout, this, &ExternalPlugin::startSession);
}

ExternalPlugin::~ExternalPlugin() = default;

void ExternalPlugin::activate(plugin::PluginHost &host)
{
    m_host = &host;
    m_policy.reset();
    m_status->begin();
    startSession();
}

void ExternalPlugin::deactivate()
{
    m_restartTimer.stop();
    m_host = nullptr;
    m_status->setState(State::Stopped);
    PluginSession *session = m_session;
    m_session.clear();
    if (!session)
        return;
    // A conexão de output com m_status continua (o receptor não é `this`): o que o processo
    // escreve no prazo de saída entra no registro uma vez só.
    session->disconnect(this);
    connect(session, &PluginSession::ended, session, &QObject::deleteLater);
    // A sessão sobrevive a este plugin (trocar de versão ou desinstalar o destrói logo depois):
    // o processo tem o prazo de saída inteiro e ninguém espera por ele na thread da interface.
    // Ela se apaga sozinha ao terminar; ao fechar o 4clip, a aplicação apaga a que restar.
    session->setParent(QCoreApplication::instance());
    session->detachHost();
    m_leaving.removeAll(nullptr);
    m_leaving.append(session);
    session->stop();
}

void ExternalPlugin::endLeavingProcesses()
{
    const QList<QPointer<PluginSession>> leaving = std::exchange(m_leaving, {});
    for (const QPointer<PluginSession> &session : leaving) {
        if (session)
            session->stopNow();
    }
}

void ExternalPlugin::inputsChanged()
{
    if (m_session && m_session->bridge())
        m_session->bridge()->refreshFromHost();
}

bool ExternalPlugin::runAction(const QString &actionId, InputId input)
{
    if (!isReady() || !m_session->bridge()->hasAction(actionId))
        return false;
    m_session->bridge()->requestAction(actionId, input);
    return true;
}

void ExternalPlugin::retranslate()
{
    m_status->retranslate();
    if (isReady())
        emit m_session->bridge()->retranslateRequested();
}

void ExternalPlugin::startSession()
{
    if (!m_host)
        return;
    auto *session = new PluginSession(m_spec, m_host, {m_options.handshakeTimeoutMs, m_options.stopGraceMs}, this);
    m_session = session;
    connect(session, &PluginSession::output, m_status, &ExternalPluginStatus::appendOutput);
    connect(session, &PluginSession::ready, this, [this] { m_status->setState(State::Running); });
    connect(session, &PluginSession::ended, this,
            [this, session](PluginSession::End end) { sessionEnded(session, end); });
    session->start();
}

void ExternalPlugin::sessionEnded(PluginSession *session, PluginSession::End end)
{
    session->deleteLater();
    m_status->flushOutput();
    if (session != m_session)
        return;
    m_session.clear();
    returnInputsToFrame();
    if (end == PluginSession::End::FailedToStart) {
        m_status->fail(ExternalPluginStatus::Failure::FailedToStart);
        showOnInputs(tr("Plugin parado"));
        return;
    }
    restartOrFail();
}

// Queda: os inputs ficam no último quadro (sem a página web); o operador vê o aviso no cartão.
void ExternalPlugin::restartOrFail()
{
    if (!m_policy.crashed()) {
        qCWarning(lcPluginsExternal) << "Plugin externo parou de vez:" << m_spec.manifest.id;
        m_status->fail(ExternalPluginStatus::Failure::TooManyCrashes);
        showOnInputs(tr("Plugin parado"));
        return;
    }
    qCWarning(lcPluginsExternal) << "Plugin externo caiu; reiniciando:" << m_spec.manifest.id;
    m_status->countRestart();
    m_status->setState(State::Restarting);
    showOnInputs(tr("Plugin reiniciando"));
    m_restartTimer.start();
}

void ExternalPlugin::showOnInputs(const QString &status)
{
    if (!m_host)
        return;
    for (const plugin::InputRef &input : m_host->inputs())
        m_host->setInputStatus(input.id, status);
}

// O processo que servia as páginas web parou (a porta dele morreu): os inputs voltam ao último
// quadro, como a SDK promete. Reiniciado, o plugin manda a página de novo (na porta nova).
void ExternalPlugin::returnInputsToFrame()
{
    if (!m_host || !m_host->showsWebPages())
        return;
    for (const plugin::InputRef &input : m_host->inputs())
        m_host->setInputWebPage(input.id, {});
}

bool ExternalPlugin::isReady() const
{
    return m_session && m_session->isReady();
}

} // namespace fourclip
