#pragma once

#include <QImage>
#include <QString>

namespace fourclip::plugincommon {

// Fundo transparente de verdade para arte feita sobre preto (faixa colorida que esmaece até o
// preto, como as imagens de fundo do Meu Hinário): o preto vira transparência e o esmaecimento
// vira alfa, sem chave. A conta: a imagem sobre preto é a cor já multiplicada pelo alfa; o alfa
// novo é o canal mais claro do pixel. Sobre preto o resultado é idêntico ao original; sobre a
// câmera, só a luz da arte aparece. Nenhum limiar: nada é cortado.
namespace BlackAsAlpha {

QImage convert(const QImage &image);

// PNG convertido de `source` em `cacheDir` (refeito quando a imagem de origem é mais nova).
// Vazio sem origem ou se não conseguiu gravar.
QString fileFor(const QString &source, const QString &cacheDir);

} // namespace BlackAsAlpha
} // namespace fourclip::plugincommon
