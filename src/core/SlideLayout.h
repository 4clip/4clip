#pragma once

#include <QRectF>
#include <QString>

namespace fourclip {

// Como o texto de um input Título ocupa o quadro (SlideContent::layout).
enum class SlideLayout {
    FullScreen, // fundo opaco no quadro todo, texto no meio
    LowerThird, // faixa embaixo à esquerda; o resto do quadro fica transparente (vai por cima da câmera)
};

namespace SlideLayouts {

// Faixa do lower third em frações do quadro (x, y, largura, altura): embaixo à esquerda, dentro
// da margem de segurança de 5% (mockup AddTitle). O motor simulado (VideoView.qml) usa as mesmas.
inline const QRectF LowerThirdBand{0.05, 0.79, 0.50, 0.16};

// Nome gravado no preset e usado no rascunho do QML ("fullScreen", "lowerThird").
QString name(SlideLayout layout);
// Nome desconhecido ou vazio: tela cheia.
SlideLayout fromName(const QString &name);

// Presets de antes do campo `layout`: os títulos criados pelos modelos como lower third
// ("Título · lower third", "Title · lower third") passam a ser lower third; o resto, tela cheia.
SlideLayout guessFromDetail(const QString &detail);

} // namespace SlideLayouts
} // namespace fourclip
