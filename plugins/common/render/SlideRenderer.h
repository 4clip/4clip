#pragma once

#include "BackgroundPainter.h"
#include "PanelStyle.h"
#include "RenderOptions.h"
#include "Slide.h"

#include <QImage>

namespace fourclip::plugincommon {

// Desenha uma tela da letra num QImage (ARGB32 premultiplied) como o panel.html do Meu Hinário:
// tela cheia com fundo, ou lower third com fundo transparente e caixa escura embaixo. Funciona
// sem janela (QT_QPA_PLATFORM=offscreen). Guarda em cache a imagem de fundo da configuração.
class SlideRenderer
{
public:
    QImage render(const PresentationSetting &setting, const Slide &slide, const RenderOptions &options = {});

private:
    void paintBackground(QPainter &painter, const PresentationSetting &setting, const RenderOptions &options);
    static void paintLyric(QPainter &painter, const PresentationSetting &setting, const Slide &slide,
                           const RenderOptions &options);

    BackgroundPainter m_background;
};

} // namespace fourclip::plugincommon
