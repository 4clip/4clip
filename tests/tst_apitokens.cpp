#include "ApiPairing.h"
#include "ApiToken.h"
#include "ApiTokenModel.h"
#include "ApiTokenRegistry.h"
#include "ApiTokenStorage.h"
#include "MemorySecretStore.h"

#include <QCryptographicHash>
#include <QFile>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace fourclip;

namespace {

// Cofre em memória em que um segredo pode existir sem deixar ler (Keychain bloqueado).
class PartlyLockedSecretStore final : public SecretStore
{
public:
    QString locked;

    QString read(const QString &key) const override { return m_memory.read(key); }
    Lookup lookup(const QString &key) const override
    {
        if (key == locked)
            return {Lookup::Status::Failed, {}};
        return m_memory.lookup(key);
    }
    bool write(const QString &key, const QString &value) override { return m_memory.write(key, value); }
    void remove(const QString &key) override { m_memory.remove(key); }

private:
    MemorySecretStore m_memory;
};

// Uma derivação em duas partes como a do obs-websocket: sha256(segredo + salt), depois + desafio.
QByteArray sha(const QByteArray &bytes)
{
    return QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toBase64();
}

QByteArray prepared(const QString &secret)
{
    return sha((secret + QStringLiteral("salt")).toUtf8());
}

QByteArray finished(const QByteArray &prepared)
{
    return sha(prepared + "desafio");
}

QByteArray answer(const QString &secret)
{
    return finished(prepared(secret));
}

} // namespace

// Tokens extras da API (permissões, cofre, QSettings) e o pareamento do app mobile, sem rede.
class TestApiTokens : public QObject
{
    Q_OBJECT

private:
    QTemporaryDir dir;
    PartlyLockedSecretStore *secrets = nullptr;
    QSettings *settings = nullptr;
    ApiToken *principal = nullptr;
    ApiTokenRegistry *tokens = nullptr;
    ApiPairing *pairing = nullptr;
    QDateTime now = QDateTime(QDate(2026, 11, 18), QTime(19, 0));
    int settingsCount = 0;

    ApiTokenRegistry *makeRegistry() { return new ApiTokenRegistry({principal, settings, secrets, [this] { return now; }}); }

    QString settingsPath() const { return dir.filePath(QStringLiteral("s%1.ini").arg(settingsCount)); }

private slots:
    void init()
    {
        secrets = new PartlyLockedSecretStore;
        settings = new QSettings(dir.filePath(QStringLiteral("s%1.ini").arg(++settingsCount)), QSettings::IniFormat);
        principal = new ApiToken(secrets);
        principal->ensure();
        tokens = makeRegistry();
        pairing = new ApiPairing({tokens, [this] { return now; }});
    }

    void cleanup()
    {
        delete pairing;
        delete tokens;
        delete principal;
        delete settings;
        delete secrets;
    }

    void permissionKeysFollowTheColumns()
    {
        QCOMPARE(ApiTokenRegistry::permissionKeys(),
                 (QStringList{QStringLiteral("read"), QStringLiteral("inputs"), QStringLiteral("broadcast"),
                              QStringLiteral("audio")}));
        QCOMPARE(apiPermissionKeys(mobileAppPermissions()),
                 (QStringList{QStringLiteral("read"), QStringLiteral("inputs"), QStringLiteral("audio")}));
        QCOMPARE(apiPermissionsFromKeys({QStringLiteral("inputs"), QStringLiteral("voar")}),
                 ApiPermissions(ApiPermission::Inputs));
    }

    void newTokenStartsWithReadAndItsSecretOnlyGoesToTheVault()
    {
        const QString secret = tokens->create(QStringLiteral("  Meu   Hinário "));
        QVERIFY(secret.startsWith(QStringLiteral("stk_")));
        QVERIFY(secret != principal->value());
        QCOMPARE(tokens->tokens().size(), 1);
        const ApiClientToken token = tokens->tokens().first();
        QCOMPARE(token.name, QStringLiteral("Meu Hinário"));
        QCOMPARE(token.permissions, ApiPermissions(ApiPermission::Read));
        QCOMPARE(token.createdAt, now);
        QVERIFY(!token.lastUsedAt.isValid());
        QCOMPARE(secrets->read(ApiTokenStorage::secretKey(token.id)), secret);

        settings->sync();
        QFile file(settingsPath());
        QVERIFY(file.open(QIODevice::ReadOnly));
        const QByteArray ini = file.readAll();
        QVERIFY(ini.contains("Meu Hin"));
        QVERIFY(!ini.contains(secret.toUtf8()));

        const QModelIndex row = tokens->model()->index(0);
        QCOMPARE(row.data(ApiTokenModel::MaskedRole).toString(), ApiToken::mask(secret));
        QVERIFY(!row.data(ApiTokenModel::MaskedRole).toString().contains(secret.mid(8)));
    }

    void emptyNameCreatesNothing()
    {
        QVERIFY(tokens->create(QStringLiteral("   ")).isEmpty());
        QCOMPARE(tokens->model()->count(), 0);
    }

    void authenticateKnowsEveryTokenAndNothingElse()
    {
        const QString deck = tokens->issue(QStringLiteral("Stream Deck"), ApiPermission::Inputs);
        const QString hymnal = tokens->issue(QStringLiteral("Meu Hinário"), ApiPermission::Read);
        QCOMPARE(tokens->authenticate(principal->value())->tokenId, ApiPrincipalTokenId);
        QVERIFY(tokens->authenticate(principal->value())->isPrincipal());
        QCOMPARE(tokens->authenticate(deck)->tokenName, QStringLiteral("Stream Deck"));
        QCOMPARE(tokens->authenticate(hymnal)->tokenName, QStringLiteral("Meu Hinário"));
        QVERIFY(!tokens->authenticate(deck.chopped(1)));
        QVERIFY(!tokens->authenticate(QString()));
        QCOMPARE(tokens->permissions(ApiPrincipalTokenId), allApiPermissions());
        QCOMPARE(tokens->permissions(tokens->authenticate(deck)->tokenId), ApiPermissions(ApiPermission::Inputs));
        QCOMPARE(tokens->permissions(QStringLiteral("nao-existe")), ApiPermissions());
    }

    void permissionsChangeOnlyWithValidInput()
    {
        tokens->create(QStringLiteral("Celular"));
        const QString id = tokens->tokens().first().id;
        QSignalSpy changed(tokens->model(), &QAbstractItemModel::dataChanged);
        QVERIFY(tokens->setPermission(id, QStringLiteral("broadcast"), true));
        QCOMPARE(tokens->permissions(id), ApiPermission::Read | ApiPermission::Broadcast);
        QCOMPARE(changed.size(), 1);
        QCOMPARE(changed.first().at(2).value<QList<int>>(), QList<int>{ApiTokenModel::PermissionsRole});
        QVERIFY(tokens->setPermission(id, QStringLiteral("read"), false));
        QCOMPARE(tokens->permissions(id), ApiPermissions(ApiPermission::Broadcast));
        QVERIFY(tokens->setPermission(id, QStringLiteral("read"), false)); // igual: sem aviso
        QCOMPARE(changed.size(), 2);
        QVERIFY(!tokens->setPermission(id, QStringLiteral("voar"), true));
        QVERIFY(!tokens->setPermission(ApiPrincipalTokenId, QStringLiteral("read"), false));
        QVERIFY(!tokens->setPermission(QStringLiteral("x"), QStringLiteral("read"), true));
    }

    void renameValidatesAndAnnounces()
    {
        tokens->create(QStringLiteral("Celular"));
        const QString id = tokens->tokens().first().id;
        QSignalSpy renamed(tokens, &ApiTokenRegistry::renamed);
        QVERIFY(tokens->rename(id, QStringLiteral(" iPhone do louvor ")));
        QCOMPARE(tokens->tokens().first().name, QStringLiteral("iPhone do louvor"));
        QCOMPARE(renamed.size(), 1);
        QCOMPARE(renamed.first().at(1).toString(), QStringLiteral("iPhone do louvor"));
        QVERIFY(!tokens->rename(id, QStringLiteral("  ")));
        QVERIFY(!tokens->rename(ApiPrincipalTokenId, QStringLiteral("Outro")));
        QVERIFY(tokens->rename(id, QString(200, QLatin1Char('a'))));
        QCOMPARE(tokens->tokens().first().name.size(), ApiTokenRegistry::MaxNameLength);
    }

    void revokeForgetsTheTokenEverywhere()
    {
        const QString secret = tokens->create(QStringLiteral("Celular"));
        const QString id = tokens->tokens().first().id;
        QSignalSpy revoked(tokens, &ApiTokenRegistry::revoked);
        QVERIFY(tokens->revoke(id));
        QCOMPARE(revoked.size(), 1);
        QCOMPARE(revoked.first().first().toString(), id);
        QVERIFY(!tokens->authenticate(secret));
        QCOMPARE(tokens->permissions(id), ApiPermissions());
        QCOMPARE(tokens->model()->count(), 0);
        QVERIFY(secrets->read(ApiTokenStorage::secretKey(id)).isEmpty());
        settings->beginGroup(QStringLiteral("api/tokens"));
        QVERIFY(settings->childGroups().isEmpty());
        settings->endGroup();
        QVERIFY(!tokens->revoke(id));
        QVERIFY(!tokens->revoke(ApiPrincipalTokenId));
    }

    void tokensSurviveARestart()
    {
        const QString deck = tokens->issue(QStringLiteral("Stream Deck"), ApiPermission::Inputs | ApiPermission::Read);
        now = now.addSecs(10);
        tokens->issue(QStringLiteral("Meu Hinário"), ApiPermission::Read);
        delete pairing;
        pairing = nullptr;
        delete tokens;
        tokens = makeRegistry();
        QCOMPARE(tokens->tokens().size(), 2);
        QCOMPARE(tokens->tokens().at(0).name, QStringLiteral("Stream Deck")); // ordem de criação
        QCOMPARE(tokens->tokens().at(0).permissions, ApiPermission::Inputs | ApiPermission::Read);
        QCOMPARE(tokens->authenticate(deck)->tokenName, QStringLiteral("Stream Deck"));
        QCOMPARE(tokens->model()->index(0).data(ApiTokenModel::MaskedRole).toString(), ApiToken::mask(deck));
        pairing = new ApiPairing({tokens, [this] { return now; }});
    }

    // Cofre que não deixa ler um segredo: o token aparece, mas não autentica, e nada é apagado.
    void unreadableSecretKeepsTheTokenButDoesNotAuthenticate()
    {
        const QString deck = tokens->issue(QStringLiteral("Stream Deck"), ApiPermission::Inputs);
        secrets->locked = ApiTokenStorage::secretKey(tokens->tokens().first().id);
        delete pairing;
        pairing = nullptr;
        delete tokens;
        tokens = makeRegistry();
        QCOMPARE(tokens->tokens().size(), 1);
        QVERIFY(!tokens->authenticate(deck));
        QVERIFY(tokens->authenticate(QString()) == std::nullopt);
        secrets->locked.clear();
        QCOMPARE(secrets->read(ApiTokenStorage::secretKey(tokens->tokens().first().id)), deck);
        pairing = new ApiPairing({tokens, [this] { return now; }});
    }

    // O HTTP pode chamar várias vezes por segundo: o uso só vai ao disco a cada minuto.
    void lastUseIsSavedAtMostOncePerMinute()
    {
        tokens->create(QStringLiteral("Planilha"));
        const QString id = tokens->tokens().first().id;
        QSignalSpy changed(tokens->model(), &QAbstractItemModel::dataChanged);
        tokens->markUsed(id);
        QCOMPARE(tokens->tokens().first().lastUsedAt, now);
        const QDateTime first = now;
        now = now.addSecs(30);
        tokens->markUsed(id);
        QCOMPARE(tokens->tokens().first().lastUsedAt, first);
        now = now.addSecs(31);
        tokens->markUsed(id);
        QCOMPARE(tokens->tokens().first().lastUsedAt, now);
        QCOMPARE(changed.size(), 2);
        tokens->markUsed(ApiPrincipalTokenId); // o principal não tem linha: nada quebra
    }
    void derivedAuthenticationFindsPrincipalAndDeviceTokens()
    {
        const QString device = tokens->issue(QStringLiteral("Companion"), ApiPermission::Read);
        const QObject owner;
        tokens->prepareDerived(&owner, prepared);
        const auto principalGrant = tokens->authenticateDerived(&owner, finished, answer(principal->value()));
        QVERIFY(principalGrant);
        QCOMPARE(principalGrant->tokenId, ApiPrincipalTokenId);
        const auto extra = tokens->authenticateDerived(&owner, finished, answer(device));
        QVERIFY(extra);
        QCOMPARE(extra->tokenName, QStringLiteral("Companion"));
        QVERIFY(!tokens->authenticateDerived(&owner, finished, answer(QStringLiteral("stk_errado"))));
        QVERIFY(!tokens->authenticateDerived(&owner, finished, QByteArray()));
        const QObject stranger; // sem preparação própria, nada confere
        QVERIFY(!tokens->authenticateDerived(&stranger, finished, answer(device)));
        tokens->revoke(extra->tokenId);
        QVERIFY(!tokens->authenticateDerived(&owner, finished, answer(device)));
        tokens->prepareDerived(&owner, {});
        QVERIFY(!tokens->authenticateDerived(&owner, finished, answer(principal->value())));
    }

    // Um login vindo da rede não consulta o cofre (o Keychain é síncrono e na thread da tela, e
    // qualquer um poderia repetir): os segredos são lidos ao preparar, e um token criado depois
    // já nasce preparado.
    void derivedAuthenticationNeverReadsTheSecretStore()
    {
        const QString before = tokens->issue(QStringLiteral("Antes"), ApiPermission::Read);
        const QObject owner;
        tokens->prepareDerived(&owner, prepared);
        const QString after = tokens->issue(QStringLiteral("Depois"), ApiPermission::Read);
        for (const ApiClientToken &token : tokens->tokens())
            secrets->remove(ApiTokenStorage::secretKey(token.id));
        QVERIFY(tokens->authenticateDerived(&owner, finished, answer(before)));
        QVERIFY(tokens->authenticateDerived(&owner, finished, answer(after)));
    }
};

QTEST_MAIN(TestApiTokens)
#include "tst_apitokens.moc"
