#include "LicenseGate.h"

#include <cmath>

namespace fourclip {

namespace {

using Gate = LicenseVerdict::Gate;
using Warning = LicenseVerdict::Warning;
using Access = LicenseDocument::Access;

int daysUntil(const QDateTime &now, const QDateTime &end)
{
    return static_cast<int>(std::ceil(static_cast<double>(now.secsTo(end)) / 86400.0));
}

LicenseVerdict closed(Gate gate)
{
    LicenseVerdict verdict;
    verdict.gate = gate;
    return verdict;
}

// O aviso mais urgente entre o fim do direito e o fim da tolerância sem internet.
LicenseVerdict open(const LicenseDocument &license, const QDateTime &now)
{
    LicenseVerdict verdict;
    verdict.gate = Gate::Open;
    const bool rightEnding = !license.renews && license.until.isValid();
    const int rightDays = rightEnding ? daysUntil(now, license.until) : -1;
    const int offlineDays = daysUntil(now, license.expiresAt);
    if (license.access == Access::Grace) {
        verdict.warning = Warning::PaymentPending;
        verdict.daysLeft = rightDays;
    } else if (rightEnding && rightDays <= LicenseVerdict::WarningDays) {
        verdict.warning = Warning::EndingSoon;
        verdict.daysLeft = rightDays;
    } else if (license.renews && offlineDays <= LicenseVerdict::WarningDays) {
        verdict.warning = Warning::ConnectSoon;
        verdict.daysLeft = offlineDays;
    }
    return verdict;
}

} // namespace

LicenseVerdict LicenseVerdict::of(const std::optional<LicenseDocument> &license, const QString &fingerprint,
                                  const QDateTime &now)
{
    if (!license || license->machine != fingerprint)
        return closed(Gate::NoLicense);
    if (license->access == Access::Expired)
        return closed(Gate::Expired);
    if (now < license->expiresAt)
        return open(*license, now);
    const bool rightStillValid = license->renews || (license->until.isValid() && now < license->until);
    return closed(rightStillValid ? Gate::NeedsInternet : Gate::Expired);
}

} // namespace fourclip
