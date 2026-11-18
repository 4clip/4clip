#pragma once

#include "ApiClientToken.h"
#include "ApiTokenStorage.h"

#include <QObject>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

#include <functional>
#include <optional>

namespace take {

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

    Q_PROPERTY(take::ApiTokenModel *model READ model CONSTANT)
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
        QByteArray digest; // do segredo; vazio se o cofre não deixou ler
    };

    Entry *find(const QString &tokenId);
    const Entry *find(const QString &tokenId) const;
    void store(const Entry &entry);
    QDateTime now() const;
    static QString cleanName(const QString &name);

    const ApiToken *m_principal = nullptr;
    ApiTokenStorage m_storage;
    Clock m_clock;
    QList<Entry> m_entries;
    ApiTokenModel *m_model = nullptr;
};

} // namespace take
