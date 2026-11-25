#pragma once

#include "ServiceAnnouncer.h"

#include <QString>

#include <memory>

namespace fourclip {

// Anúncio DNS-SD pelo Avahi no Linux (avahi-client, o daemon avahi-daemon pelo D-Bus). O laço do
// Avahi roda numa thread própria (AvahiThreadedPoll); a thread principal só mexe nele com a trava
// do laço, e as respostas (registrado, colisão de nome, daemon caiu) voltam para a thread
// principal pelo laço do Qt. Nome já usado na rede: o Avahi sugere outro ("4clip #2") e o anúncio
// segue com ele. Sem o daemon rodando, o cliente espera ele subir (AVAHI_CLIENT_NO_FAIL).
//
// ATENÇÃO: escrito sem compilar nem rodar (o desenvolvimento é no macOS). Antes de contar com ele
// no Linux, compile com avahi-client, anuncie e confira com `avahi-browse -r _fourclip._tcp`.
class AvahiServiceAnnouncer final : public ServiceAnnouncer
{
public:
    AvahiServiceAnnouncer();
    ~AvahiServiceAnnouncer() override;
    AvahiServiceAnnouncer(const AvahiServiceAnnouncer &) = delete;
    AvahiServiceAnnouncer &operator=(const AvahiServiceAnnouncer &) = delete;

    bool announce(const ServiceAnnouncement &announcement) override;
    void withdraw() override;
    bool announcing() const override { return m_announcing; }
    // Vazio até o Avahi confirmar o registro.
    QString registeredName() const { return m_registeredName; }

    struct Shared; // o que a thread do Avahi também vê (tipos do Avahi só no .cpp)
    struct Link;   // a ponte das respostas para este objeto, enquanto ele existe

private:
    bool ensureClient();
    // Na thread principal: a resposta ao anúncio `generation`; nome vazio = caiu.
    void finished(quint64 generation, const QString &registeredName);

    std::shared_ptr<Link> m_link;
    std::unique_ptr<Shared> m_shared;
    bool m_announcing = false;
    quint64 m_generation = 0;
    QString m_registeredName;
};

} // namespace fourclip
