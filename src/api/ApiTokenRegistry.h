#pragma once

#include "ApiClientToken.h"
#include "ApiTokenStorage.h"

#include <QHash>
#include <QObject>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

#include <functional>
#include <optional>

namespace fourclip {

class ApiToken;
class ApiTokenModel;

// Os tokens da API e o que cada um pode (App.api.tokens): o principal (ApiToken, pode tudo) e
// os extras por aparelho, criados aqui ou pelo pareamento do app mobile. Confere o token de um
// hello ou de um pedido HTTP contra todos, em tempo constante, e diz as permissões de um token
// na hora do pedido (desmarcar uma coluna vale para quem já está conectado).
// Revogar avisa por revoked(): o ApiController derruba as conexões daquele token.
class ApiTokenRegistry : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")
    Q_MOC_INCLUDE("ApiTokenModel.h")

    Q_PROPERTY(fourclip::ApiTokenModel *model READ model CONSTANT)
    // Chaves das colunas, na ordem da tabela ("read", "inputs", "broadcast", "audio").
    Q_PROPERTY(QStringList permissionKeys READ permissionKeys CONSTANT)
    Q_PROPERTY(int maxNameLength READ maxNameLength CONSTANT)

public:
    using Clock = std::function<QDateTime()>;

    static constexpr int MaxNameLength = 60;
    // "Usado por último" só vai ao disco a cada minuto: o HTTP pode chamar várias vezes por segundo.
    static constexpr int LastUsedSaveSeconds = 60;

    struct Parts
    {
        const ApiToken *principal = nullptr;
        QSettings *settings = nullptr;
        SecretStore *secrets = nullptr;
        Clock clock; // vazio: o relógio do sistema
    };

    explicit ApiTokenRegistry(Parts parts, QObject *parent = nullptr);

    ApiTokenModel *model() const { return m_model; }
    static QStringList permissionKeys();
    static int maxNameLength() { return MaxNameLength; }
    QList<ApiClientToken> tokens() const;

    // O token confere com algum? Compara com todos sempre (o tempo não diz qual existe).
    std::optional<ApiGrant> authenticate(const QString &candidate) const;
    // Para protocolos que não mandam o token, e sim algo calculado dele (o desafio do
    // obs-websocket). O cálculo tem duas partes: `prepare` depende só do segredo e de um salt que
    // vale até o próximo prepareDerived (no obs-websocket, base64(sha256(token + salt))); `finish`,
    // do desafio da conexão. prepareDerived lê os segredos dos extras do cofre uma vez e guarda só
    // o resultado preparado; um token criado depois é preparado na hora. Assim um Identify vindo
    // da rede nunca consulta o cofre (o Keychain é síncrono, na thread da interface, e qualquer um
    // na rede poderia repetir a tentativa sem parar). Cada servidor (`owner`) tem a sua preparação;
    // uma vazia apaga a dele.
    using Preparation = std::function<QByteArray(const QString &secret)>;
    using Derivation = std::function<QByteArray(const QByteArray &prepared)>;
    void prepareDerived(const QObject *owner, Preparation prepare);
    // `finish` de cada token preparado por `owner` comparado com `given`, com todos e em tempo
    // constante.
    std::optional<ApiGrant> authenticateDerived(const QObject *owner, const Derivation &finish, const QByteArray &given) const;
    // Do token agora; nenhuma se ele foi revogado.
    ApiPermissions permissions(const QString &tokenId) const;
    void markUsed(const QString &tokenId);

    // Token novo com estas permissões. Devolve o segredo, que só aparece esta vez; vazio se o
    // cofre recusou guardar (aí nada é criado).
    QString issue(const QString &name, ApiPermissions permissions);
    // "+ Novo token": começa só com Leitura; o operador marca o resto na tabela.
    Q_INVOKABLE QString create(const QString &name);
    Q_INVOKABLE bool rename(const QString &tokenId, const QString &name);
    Q_INVOKABLE bool setPermission(const QString &tokenId, const QString &key, bool granted);
    // Apaga do cofre e do QSettings; quem está conectado com ele cai na hora.
    Q_INVOKABLE bool revoke(const QString &tokenId);

signals:
    void renamed(const QString &tokenId, const QString &name);
    void revoked(const QString &tokenId);

private:
    struct Entry
    {
        ApiClientToken token;
        QByteArray digest;                             // do segredo; vazio se o cofre não deixou ler
        QHash<const QObject *, QByteArray> prepared; // por dono de Preparation
    };

    QHash<const QObject *, QByteArray> prepared(const QString &secret) const;
    Entry *find(const QString &tokenId);
    const Entry *find(const QString &tokenId) const;
    void store(const Entry &entry);
    QDateTime now() const;
    static QString cleanName(const QString &name);

    const ApiToken *m_principal = nullptr;
    ApiTokenStorage m_storage;
    Clock m_clock;
    QHash<const QObject *, Preparation> m_preparations;
    QList<Entry> m_entries;
    ApiTokenModel *m_model = nullptr;
};

} // namespace fourclip
