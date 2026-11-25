#pragma once

#include "InputKind.h"

#include <QString>
#include <QVariantMap>

namespace fourclip {

struct Input;

// Enquadramento da fonte de vídeo no quadro do input (settings["frameFit"]), como no vMix.
// Muda na mesma fonte (Engine::setInputFrameFit): uma câmera no ar não pisca. O zoom e o
// deslocamento da aba Posição valem por cima dele. Imagem tem o próprio ajuste ("fit").
enum class FrameFit {
    Fit,      // mostra tudo, no quadro inteiro, sem margem (4:3 ganha faixas nas laterais)
    Fill,     // cobre o quadro mantendo a proporção; corta o que sobra
    Stretch,  // ocupa o quadro deformando a imagem
    Original, // 1 pixel da fonte = 1 pixel do quadro, no centro
};

namespace FrameFits {

QString key();
// Câmera, Tela, Vídeo e Stream.
bool appliesTo(InputKind::Value kind);
// Ausente ou desconhecido (preset antigo ou de versão futura): Fit.
FrameFit of(const Input &input);
QString idOf(FrameFit fit);
FrameFit fromId(const QString &id);
// O enquadramento mudou entre duas versões do mesmo input.
bool changed(const Input &before, const Input &after);
// Configurações que recriam a fonte: sem o enquadramento.
QVariantMap sourceSettings(const QVariantMap &settings);

} // namespace FrameFits

} // namespace fourclip
