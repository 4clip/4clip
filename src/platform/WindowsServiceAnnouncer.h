#pragma once

#include "ServiceAnnouncer.h"

#include <QString>

#include <memory>

namespace fourclip {

// Anúncio DNS-SD pelo mDNS do próprio Windows 10+ (windns.h: DnsServiceRegister e
// DnsServiceDeRegister, na dnsapi), sem instalar o Bonjour. As respostas do Windows chegam numa
// thread do sistema e passam para a thread principal pelo laço do Qt; o pedido em andamento
// vive até a última resposta dele (registro, cancelamento ou retirada), mesmo que o anunciante
// já tenha saído.
//
// ATENÇÃO: escrito sem compilar nem rodar (o desenvolvimento é no macOS). Antes de contar com ele
// no Windows, compile, anuncie e confira com `dns-sd -B _fourclip._tcp` noutro aparelho.
class WindowsServiceAnnouncer final : public ServiceAnnouncer
{
public:
    WindowsServiceAnnouncer();
    ~WindowsServiceAnnouncer() override;
    WindowsServiceAnnouncer(const WindowsServiceAnnouncer &) = delete;
    WindowsServiceAnnouncer &operator=(const WindowsServiceAnnouncer &) = delete;

    bool announce(const ServiceAnnouncement &announcement) override;
    void withdraw() override;
    bool announcing() const override { return m_registration != nullptr; }
    // Vazio até o Windows confirmar o registro.
    QString registeredName() const { return m_registeredName; }

    struct Registration; // o pedido ao Windows (tipos do windns.h só no .cpp)
    struct Link;         // a ponte das respostas para este objeto, enquanto ele existe

private:
    // Na thread principal: a resposta ao registro `generation`.
    void finished(quint64 generation, bool registered, const QString &name);

    std::shared_ptr<Link> m_link;
    Registration *m_registration = nullptr; // o anúncio atual; quem apaga é a última resposta
    quint64 m_generation = 0;
    QString m_registeredName;
};

} // namespace fourclip
