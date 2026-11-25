#include "MacServiceAnnouncer.h"

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QHash>
#include <QTest>

#include <dns_sd.h>
#include <sys/select.h>

#include <functional>

using namespace fourclip;

namespace {

constexpr int WaitMs = 8000;
const char *const ServiceType = "_fourclip._tcp";

// O que o teste vê do lado de quem procura (o app 4clip Remoto faz o mesmo pelo mDNS).
struct Seen
{
    QString name;
    QByteArray domain;
    uint32_t interfaceIndex = 0;
    bool present = false;
    int port = 0;
    QHash<QByteArray, QByteArray> txt;
};

void DNSSD_API browsed(DNSServiceRef, DNSServiceFlags flags, uint32_t interfaceIndex, DNSServiceErrorType error,
                       const char *name, const char *, const char *domain, void *context)
{
    auto *seen = static_cast<Seen *>(context);
    if (error != kDNSServiceErr_NoError || QString::fromUtf8(name) != seen->name)
        return;
    seen->present = (flags & kDNSServiceFlagsAdd) != 0;
    seen->interfaceIndex = interfaceIndex;
    seen->domain = domain;
}

void DNSSD_API resolved(DNSServiceRef, DNSServiceFlags, uint32_t, DNSServiceErrorType error, const char *,
                        const char *, uint16_t port, uint16_t txtLength, const unsigned char *txt, void *context)
{
    auto *seen = static_cast<Seen *>(context);
    if (error != kDNSServiceErr_NoError)
        return;
    seen->port = ntohs(port);
    seen->txt.clear();
    for (uint16_t index = 0; index < TXTRecordGetCount(txtLength, txt); ++index) {
        char key[256];
        uint8_t valueLength = 0;
        const void *value = nullptr;
        if (TXTRecordGetItemAtIndex(txtLength, txt, index, sizeof key, key, &valueLength, &value) == kDNSServiceErr_NoError)
            seen->txt.insert(key, QByteArray(static_cast<const char *>(value), valueLength));
    }
}

// Lê as respostas de `ref` sem travar e deixa o laço do Qt rodar (o anunciador usa um
// QSocketNotifier), até `done` ou o prazo.
bool pumpUntil(DNSServiceRef ref, const std::function<bool()> &done)
{
    QElapsedTimer clock;
    clock.start();
    const int fd = DNSServiceRefSockFD(ref);
    while (!done() && clock.elapsed() < WaitMs) {
        fd_set read;
        FD_ZERO(&read);
        FD_SET(fd, &read);
        timeval none{0, 0};
        if (select(fd + 1, &read, nullptr, nullptr, &none) > 0)
            DNSServiceProcessResult(ref);
        QTest::qWait(20);
    }
    return done();
}

ServiceAnnouncement announcement(const QString &name, int port)
{
    return {QString::fromLatin1(ServiceType), name, port,
            {{"name", name.toUtf8()}, {"protocol", "1"}, {"version", "9.9.9"}, {"http", "4601"}}};
}

} // namespace

// O anúncio Bonjour de verdade (MacServiceAnnouncer), visto por um DNSServiceBrowse e um
// DNSServiceResolve no próprio teste: nome, porta e TXT; trocar de porta re-registra; retirar
// some da rede. O nome tem o pid, para dois testes ao mesmo tempo não se confundirem.
class TestMacBonjour : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        m_seen.name = QStringLiteral("4clip teste %1").arg(QCoreApplication::applicationPid());
        const DNSServiceErrorType error = DNSServiceBrowse(&m_browse, 0, kDNSServiceInterfaceIndexAny, ServiceType,
                                                           nullptr, &browsed, &m_seen);
        if (error != kDNSServiceErr_NoError)
            QSKIP("mDNSResponder indisponível nesta máquina.");
    }

    void cleanupTestCase()
    {
        m_announcer.withdraw();
        if (m_browse)
            DNSServiceRefDeallocate(m_browse);
    }

    void announcesWithPortAndTxt()
    {
        QVERIFY(m_announcer.announce(announcement(m_seen.name, 45123)));
        QVERIFY(m_announcer.announcing());
        QVERIFY(pumpUntil(m_browse, [this] { return m_seen.present; }));
        QCOMPARE(m_announcer.registeredName(), m_seen.name);
        QVERIFY(resolve(45123));
        QCOMPARE(m_seen.txt.value("name"), m_seen.name.toUtf8());
        QCOMPARE(m_seen.txt.value("protocol"), QByteArray("1"));
        QCOMPARE(m_seen.txt.value("version"), QByteArray("9.9.9"));
        QCOMPARE(m_seen.txt.value("http"), QByteArray("4601"));
    }

    void newPortRegistersAgain()
    {
        QVERIFY(m_announcer.announce(announcement(m_seen.name, 45124)));
        QVERIFY(resolve(45124));
    }

    void withdrawLeavesTheNetwork()
    {
        m_announcer.withdraw();
        QVERIFY(!m_announcer.announcing());
        QVERIFY(pumpUntil(m_browse, [this] { return !m_seen.present; }));
    }

private:
    bool resolve(int expectedPort)
    {
        m_seen.port = 0;
        DNSServiceRef ref = nullptr;
        if (DNSServiceResolve(&ref, 0, m_seen.interfaceIndex, m_seen.name.toUtf8().constData(), ServiceType,
                              m_seen.domain.constData(), &resolved, &m_seen) != kDNSServiceErr_NoError)
            return false;
        const bool ok = pumpUntil(ref, [this, expectedPort] { return m_seen.port == expectedPort; });
        DNSServiceRefDeallocate(ref);
        return ok;
    }

    MacServiceAnnouncer m_announcer;
    DNSServiceRef m_browse = nullptr;
    Seen m_seen;
};

QTEST_MAIN(TestMacBonjour)
#include "tst_macbonjour.moc"
