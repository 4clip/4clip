#pragma once

#include "ApiEndpoint.h"
#include "ServiceAnnouncer.h"

#include <QTimer>

#include <functional>
#include <memory>
#include <optional>

namespace fourclip {

// Anúncio do 4clip na rede local (mDNS/Bonjour), para o app 4clip Remoto achar o computador sem
// digitar IP: serviço _fourclip._tcp na porta do WebSocket enquanto ele está ligado. Desligar tira o
// anúncio; trocar de porta, de nome ou ligar/desligar a API HTTP anuncia de novo. TXT:
//   name=<nome do computador>  protocol=1  version=<versão do 4clip>  http=<porta> (só com o HTTP ligado)
// O nome da instância é cortado em MaxInstanceNameBytes (limite do DNS-SD) e o TXT name em
// MaxTxtNameBytes, sem partir um caractere. Se o sistema recusa o anúncio, ou ele cai depois
// (o mDNSResponder reiniciou), tenta de novo a cada RetryMs enquanto o WebSocket estiver ligado.
// Se o sistema aceita o anúncio mas não confirma o registro em ConfirmTimeoutMs, o anúncio fica
// "não confirmado" (unconfirmed()): no macOS é a permissão Rede local negada ao 4clip, quando o
// DNSServiceRegister devolve sucesso e o mDNSResponder nunca responde. Uma confirmação que chegue
// depois limpa o estado.
class ApiAnnouncement
{
public:
    static inline const QString ServiceType = QStringLiteral("_fourclip._tcp");
    static constexpr int ProtocolVersion = 1;
    static constexpr int MaxInstanceNameBytes = 63;
    static constexpr int MaxTxtNameBytes = 250; // 255 da entrada menos "name="
    static constexpr int RetryMs = 5000;
    // O mDNSResponder confirma em 1 a 2 s (sondagem do nome); 5 s deixam folga. Na primeira vez o
    // macOS pede a permissão: se o operador demora a responder, a confirmação chega depois e o
    // aviso some.
    static constexpr int ConfirmTimeoutMs = 5000;

    using UnconfirmedChanged = std::function<void()>;

    // `announcer` pode ser nulo (nada é anunciado). `unconfirmedChanged` (opcional) é chamado quando
    // unconfirmed() muda. Sai da rede ao ser destruído.
    ApiAnnouncement(std::unique_ptr<ServiceAnnouncer> announcer, QString fourclipVersion,
                    UnconfirmedChanged unconfirmedChanged = {});
    ~ApiAnnouncement();
    ApiAnnouncement(const ApiAnnouncement &) = delete;
    ApiAnnouncement &operator=(const ApiAnnouncement &) = delete;

    void update(const ApiEndpoint &endpoint);
    // O anúncio deste endpoint; nullopt com o WebSocket desligado.
    std::optional<ServiceAnnouncement> announcementFor(const ApiEndpoint &endpoint) const;

    // O sistema aceitou o anúncio, mas não confirmou o registro a tempo: o 4clip pode não estar
    // aparecendo na rede (macOS: permissão Rede local negada).
    bool unconfirmed() const { return m_unconfirmed; }

    // Se há uma nova tentativa marcada (para testes).
    bool retrying() const { return m_retry.isActive(); }

private:
    void apply();
    void lost();
    void confirmed();
    void confirmTimedOut();
    void setUnconfirmed(bool unconfirmed);

    std::unique_ptr<ServiceAnnouncer> m_announcer;
    QString m_fourclipVersion;
    std::optional<ServiceAnnouncement> m_wanted;
    std::optional<ServiceAnnouncement> m_current; // o que está de fato no ar
    QTimer m_retry;
    QTimer m_confirm;
    bool m_unconfirmed = false;
    UnconfirmedChanged m_unconfirmedChanged;
};

} // namespace fourclip
