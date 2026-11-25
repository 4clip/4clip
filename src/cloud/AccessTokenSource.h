#pragma once

#include "CloudDestination.h"

#include <QString>

#include <functional>

namespace fourclip {

// Um access token do provedor, ou o motivo de não ter um agora.
struct AccessToken
{
    QString value;
    CloudResult::Status status = CloudResult::Status::Ok; // Retry: rede; Failed: conta desconectada
    CloudMessage error;

    bool ok() const { return status == CloudResult::Status::Ok && !value.isEmpty(); }
};

// Quem entrega o access token aos pedidos do Drive (DriveAuth). Interface para o cliente não
// depender do fluxo OAuth.
class AccessTokenSource
{
public:
    using Done = std::function<void(const AccessToken &)>;

    virtual ~AccessTokenSource() = default;

    // O que impede pedir um token agora (client ID faltando, conta desconectada); vazio se nada.
    virtual CloudMessage problem() const = 0;
    // Token válido (renovado se venceu). `done` chega uma vez, depois de o método voltar.
    virtual void accessToken(Done done) = 0;
    // O provedor recusou o token (401): o próximo pedido renova.
    virtual void invalidateAccessToken() = 0;
};

} // namespace fourclip
