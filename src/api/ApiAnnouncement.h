#pragma once

#include "ApiEndpoint.h"
#include "ServiceAnnouncer.h"

#include <QTimer>

#include <memory>
#include <optional>

namespace take {

// Anúncio do Take na rede local (mDNS/Bonjour), para o app Take Remoto achar o computador sem
// digitar IP: serviço _take._tcp na porta do WebSocket enquanto ele está ligado. Desligar tira o
// anúncio; trocar de porta, de nome ou ligar/desligar a API HTTP anuncia de novo. TXT:
//   name=<nome do computador>  protocol=1  version=<versão do Take>  http=<porta> (só com o HTTP ligado)
// O nome da instância é cortado em MaxInstanceNameBytes (limite do DNS-SD) e o TXT name em
// MaxTxtNameBytes, sem partir um caractere. Se o sistema recusa o anúncio, ou ele cai depois
// (o mDNSResponder reiniciou), tenta de novo a cada RetryMs enquanto o WebSocket estiver ligado.
class ApiAnnouncement
{
public:
    static inline const QString ServiceType = QStringLiteral("_take._tcp");
    static constexpr int ProtocolVersion = 1;
    static constexpr int MaxInstanceNameBytes = 63;
    static constexpr int MaxTxtNameBytes = 250; // 255 da entrada menos "name="
    static constexpr int RetryMs = 5000;

    // `announcer` pode ser nulo (nada é anunciado). Sai da rede ao ser destruído.
    ApiAnnouncement(std::unique_ptr<ServiceAnnouncer> announcer, QString takeVersion);
    ~ApiAnnouncement();
    ApiAnnouncement(const ApiAnnouncement &) = delete;
    ApiAnnouncement &operator=(const ApiAnnouncement &) = delete;

    void update(const ApiEndpoint &endpoint);
    // O anúncio deste endpoint; nullopt com o WebSocket desligado.
    std::optional<ServiceAnnouncement> announcementFor(const ApiEndpoint &endpoint) const;

    // Se há uma nova tentativa marcada (para testes).
    bool retrying() const { return m_retry.isActive(); }

private:
    void apply();
    void lost();

    std::unique_ptr<ServiceAnnouncer> m_announcer;
    QString m_takeVersion;
    std::optional<ServiceAnnouncement> m_wanted;
    std::optional<ServiceAnnouncement> m_current; // o que está de fato no ar
    QTimer m_retry;
};

} // namespace take
