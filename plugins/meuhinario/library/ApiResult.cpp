#include "ApiResult.h"

#include <QCoreApplication>

namespace fourclip::meuhinario {

QString errorText(ApiError error)
{
    switch (error) {
    case ApiError::None: return {};
    case ApiError::Network: return QCoreApplication::translate("MeuHinario", "Sem conexão com o Meu Hinário.");
    case ApiError::SessionExpired:
        return QCoreApplication::translate("MeuHinario", "A sessão expirou. Entre de novo no Meu Hinário.");
    case ApiError::Forbidden:
        return QCoreApplication::translate("MeuHinario", "A conta não tem permissão para esta ação.");
    case ApiError::NotFound: return QCoreApplication::translate("MeuHinario", "Item não encontrado no Meu Hinário.");
    case ApiError::Rejected: return QCoreApplication::translate("MeuHinario", "O Meu Hinário recusou o pedido.");
    case ApiError::Server:
        return QCoreApplication::translate("MeuHinario", "O Meu Hinário está com problemas. Tente mais tarde.");
    case ApiError::InvalidResponse:
        return QCoreApplication::translate("MeuHinario", "Resposta inesperada do Meu Hinário.");
    }
    return {};
}

} // namespace fourclip::meuhinario
