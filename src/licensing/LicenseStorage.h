#pragma once

#include <QByteArray>
#include <QDateTime>
#include <QString>

namespace fourclip {

// O que fica no disco entre uma abertura e outra: a última licença assinada e a maior hora já
// vista (LicenseClock). Nada disso é segredo: a licença só vale com a assinatura do servidor.
struct StoredLicense
{
    QByteArray token;
    QDateTime highWater;
    QString accountEmail;    // para mostrar a conta sem internet
    QString subscriptionUrl; // "Assinar" e "Renovar" abrem esta página
};

class LicenseStorage
{
public:
    virtual ~LicenseStorage() = default;

    virtual StoredLicense load() const = 0;
    virtual void save(const StoredLicense &license) = 0;
    virtual void clear() = 0;
};

} // namespace fourclip
