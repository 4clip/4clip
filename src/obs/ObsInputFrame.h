#pragma once

#include <QImage>
#include <QSize>

#include <obs.hpp>

namespace fourclip {

// Quadro cru de um input para o conta-gotas do chroma key: as fontes da cena conteúdo
// desenhadas SEM os filtros da aba Imagem (cor e chroma ficam na própria cena conteúdo, ver
// ObsInputScenes). A libobs não desenha uma fonte pulando os filtros dela; por isso os itens
// da cena conteúdo são copiados (mesmas fontes, mesma posição e recorte) numa cena privada
// temporária, que é desenhada uma vez fora da tela e lida na hora.
//
// Chamar só na thread do Qt; entra no contexto gráfico da libobs por conta própria. A leitura
// espera a GPU terminar o quadro (é um pedido só, no clique do operador).
namespace ObsInputFrame {

QImage capture(obs_scene_t *content, QSize size);

} // namespace ObsInputFrame
} // namespace fourclip
