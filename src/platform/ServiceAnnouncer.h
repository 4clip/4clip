#pragma once

#include <QByteArray>
#include <QList>
#include <QPair>
#include <QString>

#include <functional>
#include <memory>

namespace fourclip {

// Um serviço anunciado na rede local por DNS-SD (mDNS/Bonjour): tipo ("_fourclip._tcp"), nome da
// instância (o que aparece para quem procura), porta e as entradas TXT, na ordem.
struct ServiceAnnouncement
{
    QString type;
    QString name;
    int port = 0;
    QList<QPair<QByteArray, QByteArray>> txt;

    bool operator==(const ServiceAnnouncement &) const = default;

    // Registro TXT no formato do DNS-SD: cada entrada "chave=valor" precedida do tamanho (1 byte,
    // até 255); entrada maior é cortada. Sem entradas: um byte zero (a norma pede um registro).
    QByteArray txtRecord() const;
};

// Porta para anunciar um serviço na rede local. macOS: MacServiceAnnouncer (dns_sd.h, o Bonjour
// do sistema). Windows 10+: WindowsServiceAnnouncer (windns.h). Linux com avahi-client no build:
// AvahiServiceAnnouncer; sem ele, a NullServiceAnnouncer (o app acha o 4clip pelo QR ou pelo
// endereço digitado). Os de Windows e Linux ainda não foram compilados nem testados. Testes usam
// a nula ou um falso.
class ServiceAnnouncer
{
public:
    // Chamado quando um anúncio aceito cai depois (o sistema recusou o registro na resposta, ou o
    // daemon do mDNS reiniciou): o anúncio já saiu e quem usa decide quando tentar de novo.
    using LostHandler = std::function<void()>;
    // Chamado quando o sistema confirma que o anúncio está de fato na rede (pode vir de novo, por
    // exemplo quando o nome muda por conflito). Sem essa confirmação, o anúncio aceito pode não
    // ter saído: no macOS é o que acontece com a permissão Rede local negada.
    using ConfirmedHandler = std::function<void()>;

    virtual ~ServiceAnnouncer() = default;

    // Anuncia ou troca o anúncio (o anterior sai antes). false se o sistema recusou na hora.
    virtual bool announce(const ServiceAnnouncement &announcement) = 0;
    // Tira o anúncio da rede; sem anúncio, nada muda.
    virtual void withdraw() = 0;
    virtual bool announcing() const = 0;

    void setLostHandler(LostHandler handler) { m_lost = std::move(handler); }
    void setConfirmedHandler(ConfirmedHandler handler) { m_confirmed = std::move(handler); }

protected:
    void notifyLost() const
    {
        if (m_lost)
            m_lost();
    }
    void notifyConfirmed() const
    {
        if (m_confirmed)
            m_confirmed();
    }

private:
    LostHandler m_lost;
    ConfirmedHandler m_confirmed;
};

// Não anuncia em lugar nenhum; aceita e confirma tudo para que ninguém fique tentando de novo nem
// avise de um anúncio que nunca existiu.
class NullServiceAnnouncer final : public ServiceAnnouncer
{
public:
    bool announce(const ServiceAnnouncement &) override
    {
        notifyConfirmed();
        return true;
    }
    void withdraw() override {}
    bool announcing() const override { return false; }
};

// O do sistema: Bonjour no macOS, DnsServiceRegister no Windows, Avahi no Linux (se o build achou
// o avahi-client); a nula nas outras.
std::unique_ptr<ServiceAnnouncer> makeSystemServiceAnnouncer();

} // namespace fourclip
