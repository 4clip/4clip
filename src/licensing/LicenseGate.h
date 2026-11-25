#pragma once

#include "LicenseDocument.h"

#include <QDateTime>
#include <QString>

#include <optional>

namespace fourclip {

// Regra de abertura do 4clip com a licença guardada, sem rede. Função pura: decide se o
// switcher abre e que aviso o operador vê. O bloqueio só é aplicado na abertura
// (LicenseController); com o app aberto nada é cortado.
struct LicenseVerdict
{
    enum class Gate {
        Open,
        NoLicense,    // nunca ativou neste computador (ou a licença é de outro computador)
        Expired,      // teste ou assinatura vencidos
        NeedsInternet // assinatura em dia, mas passou da tolerância sem internet
    };
    enum class Warning {
        None,
        EndingSoon,     // teste ou assinatura cancelada acabam em poucos dias
        PaymentPending, // carência: o último pagamento não foi confirmado
        ConnectSoon     // muitos dias sem internet: a licença precisa ser renovada
    };

    static constexpr int WarningDays = 7;

    Gate gate = Gate::NoLicense;
    Warning warning = Warning::None;
    int daysLeft = -1; // dias até o fim do aviso; -1 sem aviso

    static LicenseVerdict of(const std::optional<LicenseDocument> &license, const QString &fingerprint,
                             const QDateTime &now);
};

} // namespace fourclip
