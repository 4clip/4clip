#pragma once

#include <QString>

#include <functional>

// Resultado tipado de uma chamada ao MeuHinarioClient.
namespace fourclip::meuhinario {

enum class ApiError {
    None,
    Network,         // sem resposta do servidor (sem internet, timeout, DNS)
    SessionExpired,  // 401: token inválido, expirado ou revogado
    Forbidden,       // 403: token sem a habilidade necessária
    NotFound,        // 404: hino, hinário ou configuração não existe (ou não é visível)
    Rejected,        // outro 4xx (validação, limite de pedidos)
    Server,          // 5xx
    InvalidResponse, // 2xx com corpo que não é o esperado
};

// Texto curto e traduzido para mostrar ao operador.
QString errorText(ApiError error);

template<typename T>
struct ApiResult
{
    T value{};
    ApiError error = ApiError::None;

    bool ok() const { return error == ApiError::None; }
};

template<typename T>
using ApiCallback = std::function<void(const ApiResult<T> &)>;

} // namespace fourclip::meuhinario
