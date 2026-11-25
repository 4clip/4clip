#include "LocalNetworks.h"
#include "NetworkInterfaceName.h"
#include "StreamUrls.h"

#include <QNetworkInterface>
#include <QTest>
#include <QVariantMap>

#include <algorithm>

using namespace fourclip;

// As redes deste computador no input Stream que escuta: o que quem envia digita e as opções de
// "Escutar em". "Endereço deste computador" é o mesmo critério que o motor confere ao abrir a
// porta (ListenerPortProbe): loopback, VPN e nomes não aparecem como "não encontrada".
class TestLocalNetworks : public QObject
{
    Q_OBJECT

private:
    static QString address(const QVariant &entry) { return entry.toMap().value(QStringLiteral("address")).toString(); }
    static QString name(const QVariant &entry) { return entry.toMap().value(QStringLiteral("name")).toString(); }
    static bool present(const QVariant &entry) { return entry.toMap().value(QStringLiteral("present")).toBool(); }

    static QList<LocalNetworks::Candidate> machine()
    {
        return {
            {QStringLiteral("Ethernet"), QHostAddress(QStringLiteral("192.168.0.10")), true},
            {QStringLiteral("Wi-Fi"), QHostAddress(QStringLiteral("192.168.0.34")), true},
            {QStringLiteral("Tailscale"), QHostAddress(QStringLiteral("100.101.0.2")), false},
            {QStringLiteral("lo0"), QHostAddress(QStringLiteral("127.0.0.1")), false},
        };
    }

private slots:
    void senderAddressesSkipVpnAndLinkLocal()
    {
        const QList<LocalNetworks::Candidate> candidates{
            {QStringLiteral("utun3"), QHostAddress(QStringLiteral("100.64.0.2")), false},
            {QStringLiteral("Ponte"), QHostAddress(QStringLiteral("169.254.10.1")), true},
            {QStringLiteral("Parallels"), QHostAddress(QStringLiteral("100.70.0.1")), true},
            {QStringLiteral("Wi-Fi"), QHostAddress(QStringLiteral("192.168.0.10")), true},
            {QStringLiteral("Wi-Fi"), QHostAddress(QStringLiteral("fe80::1")), true},
            {QStringLiteral("lo0"), QHostAddress(QStringLiteral("127.0.0.1")), true},
        };
        const QVariantList ranked = LocalNetworks::rank(candidates);
        QCOMPARE(ranked.size(), 2);
        QCOMPARE(address(ranked.at(0)), QStringLiteral("192.168.0.10"));
        QCOMPARE(name(ranked.at(0)), QStringLiteral("Wi-Fi"));
        QCOMPARE(address(ranked.at(1)), QStringLiteral("100.70.0.1"));
    }

    void listenChoicesStartWithAllAndKeepAMissingAddress()
    {
        const QVariantList all = LocalNetworks::listenChoices(machine(), QString());
        QCOMPARE(all.size(), 3);
        QCOMPARE(address(all.at(0)), QString());
        QCOMPARE(address(all.at(1)), QStringLiteral("192.168.0.10"));
        QCOMPARE(name(all.at(2)), QStringLiteral("Wi-Fi"));
        QVERIFY(present(all.at(2)));
        QCOMPARE(LocalNetworks::listenChoices(machine(), QStringLiteral("192.168.0.34")).size(), 3); // já está

        const QVariantList missing = LocalNetworks::listenChoices(machine(), QStringLiteral("10.1.1.7"));
        QCOMPARE(missing.size(), 4);
        QCOMPARE(address(missing.last()), QStringLiteral("10.1.1.7"));
        QVERIFY(!present(missing.last()));
    }

    // Loopback, VPN e nome escutam de verdade (o motor abre a porta): não são "não encontrada".
    void loopbackVpnAndNamesAreThisComputer()
    {
        for (const QString &host : {QStringLiteral("127.0.0.1"), QStringLiteral("100.101.0.2"),
                                    QStringLiteral("localhost"), QStringLiteral("estudio.local")}) {
            QVERIFY2(LocalNetworks::isOwnHost(machine(), host), qPrintable(host));
            const QVariantList choices = LocalNetworks::listenChoices(machine(), host);
            QCOMPARE(address(choices.last()), host);
            QVERIFY2(present(choices.last()), qPrintable(host));
        }
        QVERIFY(!LocalNetworks::isOwnHost(machine(), QStringLiteral("192.0.2.1")));
    }

    void senderAddressesFollowTheListenHost()
    {
        QCOMPARE(LocalNetworks::forListenHost(machine(), QString()), LocalNetworks::rank(machine()));
        const QVariantList chosen = LocalNetworks::forListenHost(machine(), QStringLiteral("192.168.0.34"));
        QCOMPARE(chosen.size(), 1);
        QCOMPARE(name(chosen.first()), QStringLiteral("Wi-Fi"));
        QVERIFY(LocalNetworks::forListenHost(machine(), QStringLiteral("10.1.1.7")).isEmpty());

        // Fora da rede local, mas deste computador: quem envia ainda vê o endereço.
        const QVariantList vpn = LocalNetworks::forListenHost(machine(), QStringLiteral("100.101.0.2"));
        QCOMPARE(vpn.size(), 1);
        QCOMPARE(name(vpn.first()), QStringLiteral("Tailscale"));
        const QVariantList named = LocalNetworks::forListenHost(machine(), QStringLiteral("localhost"));
        QCOMPARE(named.size(), 1);
        QCOMPARE(address(named.first()), QStringLiteral("localhost"));
    }

    void formEditsTheListenHost()
    {
        StreamUrls urls;
        QCOMPARE(urls.withListenHost(QStringLiteral("srt://0.0.0.0:9000"), QStringLiteral("192.168.0.34")),
                 QStringLiteral("srt://192.168.0.34:9000"));
        QCOMPARE(urls.listenHostOf(QStringLiteral("srt://192.168.0.34:9000")), QStringLiteral("192.168.0.34"));
    }

    // Interface que o macOS não lista em Ajustes › Rede (lo0) fica com o nome do Qt.
    void interfaceNameFallsBackToQt()
    {
        const QList<QNetworkInterface> all = QNetworkInterface::allInterfaces();
        const auto loopback = std::find_if(all.cbegin(), all.cend(), [](const QNetworkInterface &each) {
            return each.flags().testFlag(QNetworkInterface::IsLoopBack);
        });
        if (loopback == all.cend())
            QSKIP("sem interface de loopback");
        QCOMPARE(networkInterfaceName(*loopback), loopback->humanReadableName());
    }
};

QTEST_MAIN(TestLocalNetworks)
#include "tst_localnetworks.moc"
