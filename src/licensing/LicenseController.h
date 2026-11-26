#pragma once

#include "LicenseClock.h"
#include "LicenseDocument.h"
#include "LicenseGate.h"
#include "LicenseKeys.h"
#include "LicenseStorage.h"
#include "MachineIdentity.h"

#include <QDateTime>
#include <QObject>
#include <QtQml/qqmlregistration.h>
#include <QTimer>
#include <QUrl>

#include <functional>
#include <optional>

namespace fourclip {

class AccountLogin;
class LicenseServer;
class SecretStore;
struct LicenseReply;
struct ReleaseReply;

// O que o LicenseController usa de fora. Tudo por interface para os testes (relógio, servidor,
// cofre e disco falsos).
struct LicenseEnvironment
{
    LicenseServer *server = nullptr;
    SecretStore *secrets = nullptr;
    LicenseStorage *storage = nullptr;
    LicenseClock::Source clock;
    MachineIdentity machine;
    LicenseKeys keys;
    QUrl accountUrl; // página da assinatura quando o servidor ainda não mandou outra
    std::function<void(const QUrl &)> openUrl;
};

// Assinatura deste computador (App.license). Regras:
// - o bloqueio só vale na abertura: depois que o switcher abriu, nada fecha até o 4clip fechar,
//   nem com a assinatura vencendo no meio do culto;
// - sem internet, a licença guardada vale até `exp` (30 dias numa assinatura em dia);
// - com internet, renova a licença na abertura e a cada 6 horas;
// - sem chave pública no build (desenvolvimento, código aberto), não confere nada;
// - o link fourclip://signin da conta só entra numa conta quando este computador não tem nenhuma:
//   um link de fora nunca troca a conta em uso.
class LicenseController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    // Os enums repetem nomes (None, Expired): no QML, sempre LicenseController.Enum.Valor.
    Q_CLASSINFO("RegisterEnumClassesUnscoped", "false")
    Q_PROPERTY(bool enabled READ enabled CONSTANT)
    Q_PROPERTY(bool locked READ locked NOTIFY changed)
    Q_PROPERTY(LockReason lockReason READ lockReason NOTIFY changed)
    Q_PROPERTY(Access access READ access NOTIFY changed)
    Q_PROPERTY(Warning warning READ warning NOTIFY changed)
    Q_PROPERTY(int daysLeft READ daysLeft NOTIFY changed)
    Q_PROPERTY(QDateTime until READ until NOTIFY changed)
    Q_PROPERTY(QString plan READ plan NOTIFY changed)
    Q_PROPERTY(bool renews READ renews NOTIFY changed)
    Q_PROPERTY(bool signedIn READ signedIn NOTIFY changed)
    Q_PROPERTY(QString accountEmail READ accountEmail NOTIFY changed)
    Q_PROPERTY(QString otherComputer READ otherComputer NOTIFY changed)
    Q_PROPERTY(int releasesLeft READ releasesLeft NOTIFY changed)
    Q_PROPERTY(QDateTime nextReleaseAt READ nextReleaseAt NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(Problem problem READ problem NOTIFY changed)
    Q_PROPERTY(bool clockBehind READ clockBehind NOTIFY changed)
    Q_PROPERTY(QString computerName READ computerName CONSTANT)
    Q_PROPERTY(fourclip::AccountLogin *login READ login CONSTANT)

public:
    enum class LockReason { None, SignIn, Activate, Expired, TrialUsed, OtherComputer, NeedsInternet };
    Q_ENUM(LockReason)
    enum class Access { None, Trial, Active, Grace, Cancelled, Expired };
    Q_ENUM(Access)
    enum class Warning { None, EndingSoon, PaymentPending, ConnectSoon };
    Q_ENUM(Warning)
    enum class Problem { None, Offline, ReleaseLimit };
    Q_ENUM(Problem)

    static constexpr int RefreshIntervalMs = 6 * 60 * 60 * 1000;
    static constexpr int RetryWhileLockedMs = 60 * 1000;
    static inline const QString TokenKey = QStringLiteral("license/token");

    explicit LicenseController(LicenseEnvironment environment, QObject *parent = nullptr);
    ~LicenseController() override;

    // Lê a licença guardada, decide a abertura e, com conta, pede uma licença nova.
    void start();

    bool enabled() const { return !m_env.keys.isEmpty(); }
    bool locked() const { return m_locked; }
    LockReason lockReason() const { return m_lockReason; }
    Access access() const;
    Warning warning() const;
    int daysLeft() const { return m_verdict.daysLeft; }
    QDateTime until() const;
    QString plan() const;
    bool renews() const;
    bool signedIn() const { return !m_token.isEmpty(); }
    QString accountEmail() const { return m_stored.accountEmail; }
    QString otherComputer() const { return m_otherComputer; }
    int releasesLeft() const { return m_releasesLeft; }
    QDateTime nextReleaseAt() const { return m_nextReleaseAt; }
    bool busy() const { return m_busy; }
    Problem problem() const { return m_problem; }
    bool clockBehind() const { return m_clock.systemClockBehind(); }
    QString computerName() const { return m_env.machine.name; }
    AccountLogin *login() const { return m_login; }

    // true se o link é um fourclip://signin (tratado aqui, mesmo quando ignorado).
    bool openSignInLink(const QUrl &url);

    Q_INVOKABLE void signIn();
    Q_INVOKABLE void verifyNow();
    Q_INVOKABLE void useThisComputer();
    Q_INVOKABLE void releaseThisComputer();
    Q_INVOKABLE void signOut();
    Q_INVOKABLE void openSubscription();

signals:
    void changed();
    // Chegou um link de entrada: a janela deve aparecer na frente das outras.
    void activationRequested();

private:
    QString deviceName() const;
    void onSignedIn(const QString &token);
    void onLicenseReply(const LicenseReply &reply);
    void onReleaseReply(const ReleaseReply &reply);
    void acceptLicense(const LicenseReply &reply);
    void forgetAccount();
    void evaluate();
    LockReason reasonFor(LicenseVerdict::Gate gate) const;
    void persist();
    void scheduleRefresh();
    void setBusy(bool busy);

    LicenseEnvironment m_env;
    LicenseClock m_clock;
    AccountLogin *m_login;
    QTimer m_refreshTimer;
    StoredLicense m_stored;
    std::optional<LicenseDocument> m_document;
    LicenseVerdict m_verdict;
    QString m_token;
    bool m_locked = false;
    bool m_sessionOpen = false;
    LockReason m_lockReason = LockReason::None;
    bool m_trialUsed = false;
    QString m_otherComputer;
    int m_releasesLeft = 0;
    QDateTime m_nextReleaseAt;
    bool m_busy = false;
    Problem m_problem = Problem::None;
};

} // namespace fourclip
