#include "ApiPairing.h"

#include "ApiToken.h"
#include "ApiTokenRegistry.h"
#include "Logging.h"

#include <QRandomGenerator>

namespace fourclip {

namespace {

constexpr int CountdownMs = 1000;
constexpr qint64 MsPerSecond = 1000;
constexpr int CodeRange = 1000000; // 10^CodeDigits

} // namespace

ApiPairing::ApiPairing(Parts parts, QObject *parent)
    : QObject(parent)
    , m_tokens(parts.tokens)
    , m_clock(std::move(parts.clock))
{
    Q_ASSERT(parts.tokens);
    m_countdown.setInterval(CountdownMs);
    connect(&m_countdown, &QTimer::timeout, this, &ApiPairing::tick);
    connect(this, &ApiPairing::codeChanged, this, &ApiPairing::updateLink);
}

// "482 913": mais fácil de ler em voz alta e de digitar no celular.
QString ApiPairing::code() const
{
    if (!active())
        return {};
    const int half = CodeDigits / 2;
    return m_code.left(half) + QLatin1Char(' ') + m_code.mid(half);
}

bool ApiPairing::active() const
{
    return !m_code.isEmpty() && now() < m_expiresAt;
}

// Arredonda para cima: só chega a 0 quando o código já venceu (secsTo truncaria e mostraria
// "0:00" com o código ainda valendo).
int ApiPairing::secondsLeft() const
{
    return active() ? int((now().msecsTo(m_expiresAt) + MsPerSecond - 1) / MsPerSecond) : 0;
}

QStringList ApiPairing::permissionKeys()
{
    return apiPermissionKeys(mobileAppPermissions());
}

void ApiPairing::setEndpoint(const ApiEndpoint &endpoint)
{
    if (m_endpoint == endpoint)
        return;
    m_endpoint = endpoint;
    updateLink();
}

void ApiPairing::generate()
{
    m_code = newCode();
    m_expiresAt = now().addSecs(ValiditySeconds);
    m_pairedName.clear();
    m_failures.clear(); // quem enchia a janela não trava o código novo do operador
    m_shownSeconds = secondsLeft();
    m_countdown.start();
    qCInfo(lcApi) << "Código de pareamento gerado"; // o código nunca vai para o log
    emit codeChanged();
    emit secondsLeftChanged();
}

ApiPairing::Result ApiPairing::pair(const QString &candidate, const QString &client)
{
    if (locked())
        return {Outcome::TooManyAttempts, {}, {}};
    if (m_code.isEmpty()) // nada a adivinhar: não conta na janela (a conexão ainda conta)
        return {Outcome::InvalidCode, {}, {}};
    QString given = candidate;
    given.remove(QLatin1Char(' '));
    if (!ApiToken::sameDigest(ApiToken::digest(m_code), ApiToken::digest(given))) {
        countFailure();
        return {Outcome::InvalidCode, {}, {}};
    }
    if (!active()) {
        countFailure();
        return {Outcome::Expired, {}, {}};
    }
    return issueToken(client);
}

ApiPairing::Result ApiPairing::issueToken(const QString &client)
{
    const QString name = client.trimmed().isEmpty() ? tr("App mobile") : client;
    const QString token = m_tokens->issue(name, mobileAppPermissions());
    if (token.isEmpty())
        return {Outcome::Failed, {}, {}};
    m_code.clear(); // uso único
    m_countdown.stop();
    m_pairedName = m_tokens->tokens().constLast().name;
    qCInfo(lcApi) << "App pareado pela API";
    emit codeChanged();
    emit secondsLeftChanged();
    return {Outcome::Paired, token, mobileAppPermissions()};
}

// A contagem regressiva da tela; ao vencer de fato (não pelo segundo mostrado), o cartão volta
// a "Gerar código".
void ApiPairing::tick()
{
    const int seconds = secondsLeft();
    if (seconds != m_shownSeconds) {
        m_shownSeconds = seconds;
        emit secondsLeftChanged();
    }
    if (!active()) {
        m_countdown.stop();
        emit codeChanged();
    }
}

void ApiPairing::updateLink()
{
    const QString link = active() ? ApiPairingLink::build(m_endpoint, m_code) : QString();
    if (link == m_link)
        return;
    m_link = link;
    emit linkChanged();
}

bool ApiPairing::locked()
{
    const QDateTime windowStart = now().addSecs(-FailureWindowSeconds);
    m_failures.removeIf([&windowStart](const QDateTime &time) { return time <= windowStart; });
    return m_failures.size() >= MaxFailuresPerWindow;
}

void ApiPairing::countFailure()
{
    m_failures.append(now());
    qCInfo(lcApi) << "Tentativa de pareamento recusada";
}

QDateTime ApiPairing::now() const
{
    return m_clock ? m_clock() : QDateTime::currentDateTime();
}

QString ApiPairing::newCode()
{
    const int value = int(QRandomGenerator::system()->bounded(CodeRange));
    return QStringLiteral("%1").arg(value, CodeDigits, 10, QLatin1Char('0'));
}

} // namespace fourclip
