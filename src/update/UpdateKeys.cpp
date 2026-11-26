#include "UpdateConfig.h"

namespace fourclip {

// Chaves públicas de atualização (base64 dos 32 bytes crus da chave Ed25519). A privada
// correspondente fica só no secret FOURCLIP_UPDATE_SIGNING_KEY do GitHub; como gerar e trocar está
// em docs/ATUALIZACOES.md. Na troca de chave, a nova entra aqui ao lado da antiga por pelo menos
// uma versão, e só depois a antiga sai.
// Vazio, o 4clip não procuraria atualizações (Configurações › Sobre explicaria e apontaria o site).
QList<QByteArray> embeddedUpdateKeys()
{
    return {
        "y+aaWI9uiBkCJ8Pb6OXVtJ6qODW45FgtybIrQznxN1o=", // id 9b307389de2f3321, criada em 25/11/2026
    };
}

} // namespace fourclip
