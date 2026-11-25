#pragma once

#include <functional>

// Resultado tipado das chamadas do plugin Bíblia. O texto para o operador fica no app/
// (ErrorTexts), não aqui.
namespace fourclip::biblia {

enum class BibleError {
    None,
    Network,          // sem resposta do servidor (sem internet, timeout, DNS)
    NotFound,         // 404, ou id de versão inválido (nem vai à rede)
    Throttled,        // 429: muitos downloads seguidos
    Server,           // 5xx ou outra recusa do servidor
    TooLarge,         // pacote maior que BibleClient::MaxPackageBytes
    ChecksumMismatch, // sem X-Content-SHA256 ou sha256 do corpo diferente
    InvalidPackage,   // corpo fora do formato (pacote ou lista de versões)
    Storage,          // não foi possível gravar no disco
};

template<typename T>
struct BibleResult
{
    T value{};
    BibleError error = BibleError::None;

    bool ok() const { return error == BibleError::None; }
};

template<typename T>
using BibleCallback = std::function<void(const BibleResult<T> &)>;

} // namespace fourclip::biblia
