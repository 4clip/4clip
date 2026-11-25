#pragma once

#include "ServiceAnnouncer.h"

#include <QSocketNotifier>

#include <dns_sd.h>

#include <memory>

namespace fourclip {

// Anúncio DNS-SD pelo Bonjour do macOS (dns_sd.h, DNSServiceRegister). A resposta do daemon
// (mDNSResponder) chega pelo socket do registro, lido no laço do Qt por um QSocketNotifier: nada
// bloqueia nem cria thread. Se outro aparelho já usa o nome, o sistema registra com " (2)" e
// registeredName() diz qual ficou.
class MacServiceAnnouncer final : public ServiceAnnouncer
{
public:
    MacServiceAnnouncer() = default;
    ~MacServiceAnnouncer() override;
    MacServiceAnnouncer(const MacServiceAnnouncer &) = delete;
    MacServiceAnnouncer &operator=(const MacServiceAnnouncer &) = delete;

    bool announce(const ServiceAnnouncement &announcement) override;
    void withdraw() override;
    bool announcing() const override { return m_ref != nullptr; }
    // Vazio até o sistema confirmar o registro.
    QString registeredName() const { return m_registeredName; }

private:
    static void DNSSD_API registered(DNSServiceRef ref, DNSServiceFlags flags, DNSServiceErrorType error,
                                     const char *name, const char *type, const char *domain, void *context);
    void processReply();

    DNSServiceRef m_ref = nullptr;
    std::unique_ptr<QSocketNotifier> m_notifier;
    QString m_registeredName;
};

} // namespace fourclip
