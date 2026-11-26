#include "LicenseController.h"

#include "AccountLogin.h"
#include "LicenseServer.h"
#include "Logging.h"
#include "SecretStore.h"
#include "SignInLink.h"

namespace fourclip {

namespace {

using Gate = LicenseVerdict::Gate;

LicenseController::Access accessOf(LicenseDocument::Access access)
{
    using A = LicenseController::Access;
    switch (access) {
    case LicenseDocument::Access::Trial: return A::Trial;
    case LicenseDocument::Access::Active: return A::Active;
    case LicenseDocument::Access::Grace: return A::Grace;
    case LicenseDocument::Access::Cancelled: return A::Cancelled;
    case LicenseDocument::Access::Expired: return A::Expired;
    }
    return A::None;
}

} // namespace

LicenseController::LicenseController(LicenseEnvironment environment, QObject *parent)
    : QObject(parent)
    , m_env(std::move(environment))
    , m_clock(m_env.clock)
    , m_login(new AccountLogin(m_env.server, this))
{
    m_refreshTimer.setSingleShot(true);
    connect(&m_refreshTimer, &QTimer::timeout, this, &LicenseController::verifyNow);
    connect(m_login, &AccountLogin::approved, this, &LicenseController::onSignedIn);
    // O código chegou: abre o navegador na página de confirmação, já com o código.
    connect(m_login, &AccountLogin::codeChanged, this, [this] {
        if (!m_login->verificationUrl().isEmpty() && m_env.openUrl)
            m_env.openUrl(QUrl(m_login->verificationUrl()));
    });
}

LicenseController::~LicenseController() = default;

void LicenseController::start()
{
    if (!enabled()) {
        m_sessionOpen = true;
        return;
    }
    m_stored = m_env.storage->load();
    m_clock.observe(m_stored.highWater);
    m_clock.observe(m_clock.now());
    m_document = LicenseDocument::verify(m_stored.token, m_env.keys);
    m_token = m_env.secrets->read(TokenKey);
    persist();
    evaluate();
    verifyNow();
}

LicenseController::Access LicenseController::access() const
{
    return m_document && m_document->machine == m_env.machine.fingerprint ? accessOf(m_document->access)
                                                                           : Access::None;
}

LicenseController::Warning LicenseController::warning() const
{
    return static_cast<Warning>(m_verdict.warning);
}

QDateTime LicenseController::until() const
{
    return m_document ? m_document->until : QDateTime();
}

QString LicenseController::plan() const
{
    return m_document ? m_document->plan : QString();
}

bool LicenseController::renews() const
{
    return m_document && m_document->renews;
}

bool LicenseController::openSignInLink(const QUrl &url)
{
    const SignInLink link = SignInLink::parse(url);
    if (!link.recognized)
        return false;
    emit activationRequested();
    if (!enabled() || signedIn() || link.code.isEmpty()) {
        qCInfo(lcLicense) << "link de entrada ignorado: sem licenciamento, já há conta ou código malformado";
        return true;
    }
    m_login->redeem(link.code, deviceName());
    return true;
}

void LicenseController::signIn()
{
    m_login->start(deviceName());
}

QString LicenseController::deviceName() const
{
    return tr("4clip · %1").arg(m_env.machine.name);
}

void LicenseController::verifyNow()
{
    if (!enabled() || m_token.isEmpty() || m_busy)
        return;
    setBusy(true);
    m_env.server->requestLicense(m_token, m_env.machine, [this](const LicenseReply &reply) { onLicenseReply(reply); });
}

void LicenseController::useThisComputer()
{
    if (m_token.isEmpty() || m_busy)
        return;
    setBusy(true);
    m_env.server->moveLicenseHere(m_token, m_env.machine, [this](const LicenseReply &reply) { onLicenseReply(reply); });
}

void LicenseController::releaseThisComputer()
{
    if (m_token.isEmpty() || m_busy)
        return;
    setBusy(true);
    m_env.server->releaseMachine(m_token, m_env.machine.fingerprint,
                                 [this](const ReleaseReply &reply) { onReleaseReply(reply); });
}

void LicenseController::signOut()
{
    if (!m_token.isEmpty())
        m_env.server->revokeToken(m_token);
    forgetAccount();
}

void LicenseController::openSubscription()
{
    const QUrl url(m_stored.subscriptionUrl);
    if (m_env.openUrl)
        m_env.openUrl(url.isValid() && !url.isEmpty() ? url : m_env.accountUrl);
}

void LicenseController::onSignedIn(const QString &token)
{
    m_token = token;
    m_env.secrets->write(TokenKey, token);
    m_problem = Problem::None;
    evaluate();
    verifyNow();
}

void LicenseController::onLicenseReply(const LicenseReply &reply)
{
    using Kind = LicenseReply::Kind;
    m_busy = false;
    m_problem = Problem::None;
    switch (reply.kind) {
    case Kind::Licensed: acceptLicense(reply); break;
    case Kind::MachineLimit:
        m_otherComputer = reply.otherMachine;
        m_releasesLeft = reply.releasesLeft;
        break;
    case Kind::ReleaseLimit:
        m_problem = Problem::ReleaseLimit;
        m_nextReleaseAt = reply.nextReleaseAt;
        break;
    case Kind::Unauthorized: forgetAccount(); return;
    case Kind::Failed: m_problem = Problem::Offline; break;
    }
    evaluate();
    scheduleRefresh();
}

void LicenseController::acceptLicense(const LicenseReply &reply)
{
    const auto document = LicenseDocument::verify(reply.license, m_env.keys);
    if (!document || document->machine != m_env.machine.fingerprint) {
        qCWarning(lcLicense) << "licença recebida não confere com a chave ou com este computador";
        m_problem = Problem::Offline;
        return;
    }
    m_document = document;
    m_clock.observe(document->issuedAt);
    m_stored.token = reply.license;
    m_stored.accountEmail = reply.accountEmail;
    m_stored.subscriptionUrl = reply.subscriptionUrl;
    m_trialUsed = reply.trialUsed;
    m_otherComputer.clear();
    persist();
}

void LicenseController::onReleaseReply(const ReleaseReply &reply)
{
    m_busy = false;
    switch (reply.kind) {
    case ReleaseReply::Kind::Released: forgetAccount(); return;
    case ReleaseReply::Kind::ReleaseLimit:
        m_problem = Problem::ReleaseLimit;
        m_nextReleaseAt = reply.nextReleaseAt;
        break;
    case ReleaseReply::Kind::Unauthorized: forgetAccount(); return;
    case ReleaseReply::Kind::Failed: m_problem = Problem::Offline; break;
    }
    emit changed();
}

// Sair ou liberar: este computador esquece a conta e a licença. O que já está aberto continua.
void LicenseController::forgetAccount()
{
    m_login->cancel();
    m_token.clear();
    m_env.secrets->remove(TokenKey);
    m_document.reset();
    m_stored = {{}, m_clock.highWater(), {}, m_stored.subscriptionUrl};
    m_otherComputer.clear();
    m_refreshTimer.stop();
    m_busy = false;
    persist();
    evaluate();
}

void LicenseController::evaluate()
{
    m_verdict = LicenseVerdict::of(m_document, m_env.machine.fingerprint, m_clock.now());
    if (m_verdict.gate == Gate::Open)
        m_sessionOpen = true;
    m_locked = !m_sessionOpen;
    m_lockReason = m_locked ? reasonFor(m_verdict.gate) : LockReason::None;
    emit changed();
}

LicenseController::LockReason LicenseController::reasonFor(Gate gate) const
{
    if (m_token.isEmpty())
        return LockReason::SignIn;
    if (!m_otherComputer.isEmpty())
        return LockReason::OtherComputer;
    switch (gate) {
    case Gate::Expired: return m_trialUsed ? LockReason::TrialUsed : LockReason::Expired;
    case Gate::NeedsInternet: return LockReason::NeedsInternet;
    case Gate::NoLicense: return LockReason::Activate;
    case Gate::Open: break;
    }
    return LockReason::None;
}

void LicenseController::persist()
{
    m_stored.highWater = m_clock.highWater();
    m_env.storage->save(m_stored);
}

void LicenseController::scheduleRefresh()
{
    if (!m_token.isEmpty())
        m_refreshTimer.start(m_locked ? RetryWhileLockedMs : RefreshIntervalMs);
}

void LicenseController::setBusy(bool busy)
{
    if (busy == m_busy)
        return;
    m_busy = busy;
    emit changed();
}

} // namespace fourclip
