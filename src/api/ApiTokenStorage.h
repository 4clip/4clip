#pragma once

#include "ApiClientToken.h"

#include <QList>

class QSettings;

namespace fourclip {

class SecretStore;

// Onde os tokens extras da API ficam: metadados no QSettings do computador ("api/tokens/<id>/…")
// e o segredo de cada um no cofre do sistema ("api/tokens/<id>"). Valem para o computador,
// não para o preset, como o token principal.
class ApiTokenStorage
{
public:
    struct Stored
    {
        ApiClientToken token;
        QString secret; // vazio se o cofre não deixou ler: o token existe, mas não autentica
    };

    ApiTokenStorage(QSettings *settings, SecretStore *secrets);

    QList<Stored> load() const;
    // false se o cofre recusou: nada é gravado (um token sem segredo não serviria para nada).
    bool add(const ApiClientToken &token, const QString &secret);
    void save(const ApiClientToken &token);
    void remove(const QString &id);
    // O segredo do token lido do cofre agora; vazio se não existe ou o cofre não deixou ler.
    QString secret(const QString &id) const;

    static QString secretKey(const QString &id);

private:
    static QString group(const QString &id);

    QSettings *m_settings = nullptr;
    SecretStore *m_secrets = nullptr;
};

} // namespace fourclip
