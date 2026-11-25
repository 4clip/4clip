#include "UpdateConfig.h"

namespace airo {

// Chaves públicas de atualização (base64 dos 32 bytes crus da chave Ed25519). A privada
// correspondente fica só no secret AIRO_UPDATE_SIGNING_KEY do GitHub; como gerar e trocar está
// em docs/ATUALIZACOES.md. Na troca de chave, a nova entra aqui ao lado da antiga por pelo menos
// uma versão, e só depois a antiga sai.
// Vazio: o Airo não procura atualizações (Configurações › Sobre explica e aponta o site).
QList<QByteArray> embeddedUpdateKeys()
{
    return {
    };
}

} // namespace airo
