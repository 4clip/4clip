#include "LocalNetworks.h"

#include "NetworkInterfaceName.h"

#include <QNetworkInterface>
#include <QVariantMap>

#include <algorithm>

namespace fourclip::LocalNetworks {

namespace {

const QString AddressKey = QStringLiteral("address");
const QString NameKey = QStringLiteral("name");
const QString PresentKey = QStringLiteral("present");

bool isPrivate(const QHostAddress &address)
{
    static const QList<QPair<QHostAddress, int>> privateRanges{
        QHostAddress::parseSubnet(QStringLiteral("192.168.0.0/16")),
        QHostAddress::parseSubnet(QStringLiteral("10.0.0.0/8")),
        QHostAddress::parseSubnet(QStringLiteral("172.16.0.0/12")),
    };
    return std::any_of(privateRanges.cbegin(), privateRanges.cend(),
                       [&address](const auto &range) { return address.isInSubnet(range); });
}

bool isLanAddress(const Candidate &candidate)
{
    const QHostAddress &address = candidate.address;
    return candidate.usable && address.protocol() == QAbstractSocket::IPv4Protocol && !address.isLoopback()
        && !address.isLinkLocal();
}

bool hasAddress(const QVariantList &ranked, const QString &address)
{
    return std::any_of(ranked.cbegin(), ranked.cend(),
                       [&address](const QVariant &each) { return each.toMap().value(AddressKey) == address; });
}

// O nome da interface que tem `host` (VPN, loopback); vazio para um nome de máquina.
QString interfaceOf(const QList<Candidate> &candidates, const QString &host)
{
    const QHostAddress address(host);
    const auto it = std::find_if(candidates.cbegin(), candidates.cend(),
                                 [&address](const Candidate &each) { return each.address.isEqual(address); });
    return it != candidates.cend() ? it->interfaceName : QString();
}

} // namespace

QList<Candidate> current()
{
    QList<Candidate> candidates;
    for (const QNetworkInterface &interface : QNetworkInterface::allInterfaces()) {
        const auto flags = interface.flags();
        const bool usable = flags.testFlag(QNetworkInterface::IsUp) && flags.testFlag(QNetworkInterface::IsRunning)
                         && !flags.testFlag(QNetworkInterface::IsLoopBack)
                         && !flags.testFlag(QNetworkInterface::IsPointToPoint);
        const QString name = networkInterfaceName(interface);
        for (const QNetworkAddressEntry &entry : interface.addressEntries())
            candidates.append({name, entry.ip(), usable});
    }
    return candidates;
}

QVariantList rank(const QList<Candidate> &candidates)
{
    QList<Candidate> lan;
    std::copy_if(candidates.cbegin(), candidates.cend(), std::back_inserter(lan), isLanAddress);
    std::stable_partition(lan.begin(), lan.end(), [](const Candidate &each) { return isPrivate(each.address); });
    QVariantList result;
    for (const Candidate &each : lan)
        result.append(QVariantMap{{NameKey, each.interfaceName}, {AddressKey, each.address.toString()}});
    return result;
}

bool isOwnHost(const QList<Candidate> &candidates, const QString &host)
{
    const QHostAddress address(host);
    if (address.isNull())
        return true; // nome: não dá para saber sem DNS, o libsrt decide (ListenerPortProbe::check)
    return std::any_of(candidates.cbegin(), candidates.cend(),
                       [&address](const Candidate &each) { return each.address.isEqual(address); });
}

QVariantList listenChoices(const QList<Candidate> &candidates, const QString &listenHost)
{
    const QVariantList ranked = rank(candidates);
    QVariantList choices{QVariantMap{{AddressKey, QString()}, {NameKey, QString()}, {PresentKey, true}}};
    for (const QVariant &each : ranked) {
        QVariantMap choice = each.toMap();
        choice.insert(PresentKey, true);
        choices.append(choice);
    }
    if (!listenHost.isEmpty() && !hasAddress(ranked, listenHost)) {
        choices.append(QVariantMap{{AddressKey, listenHost},
                                   {NameKey, QString()},
                                   {PresentKey, isOwnHost(candidates, listenHost)}});
    }
    return choices;
}

QVariantList forListenHost(const QList<Candidate> &candidates, const QString &listenHost)
{
    const QVariantList ranked = rank(candidates);
    if (listenHost.isEmpty())
        return ranked;
    QVariantList chosen;
    std::copy_if(ranked.cbegin(), ranked.cend(), std::back_inserter(chosen),
                 [&listenHost](const QVariant &each) { return each.toMap().value(AddressKey) == listenHost; });
    if (chosen.isEmpty() && isOwnHost(candidates, listenHost))
        chosen.append(QVariantMap{{NameKey, interfaceOf(candidates, listenHost)}, {AddressKey, listenHost}});
    return chosen;
}

} // namespace fourclip::LocalNetworks
