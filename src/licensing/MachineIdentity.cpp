#include "MachineIdentity.h"

#include "ComputerName.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QSysInfo>

namespace airo {

namespace {

// Sal fixo: o hash do Airo não coincide com o de outro programa que use o mesmo identificador.
constexpr char FingerprintSalt[] = "airo-license-v1:";

} // namespace

MachineIdentity MachineIdentity::current()
{
    QByteArray systemId = QSysInfo::machineUniqueId();
    if (systemId.isEmpty())
        systemId = QSysInfo::machineHostName().toUtf8();
    return {fingerprintOf(systemId), computerName(), QCoreApplication::applicationVersion()};
}

QString MachineIdentity::fingerprintOf(const QByteArray &systemId)
{
    return QString::fromLatin1(
        QCryptographicHash::hash(QByteArray(FingerprintSalt) + systemId, QCryptographicHash::Sha256).toHex());
}

} // namespace airo
