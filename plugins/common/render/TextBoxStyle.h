#pragma once

#include "PanelStyle.h"

#include <QColor>
#include <QSize>

namespace fourclip::plugincommon {

// Geometria e cores da caixa da letra já em pixels do quadro, como o CSS de #lyric no
// panel.html do Meu Hinário (estilo padrão, lower third e o bloco `appearance`).
struct TextBoxStyle
{
    enum class Anchor { Top, Center, Bottom };

    qreal width = 0;       // largura total da caixa (box-sizing: border-box)
    qreal paddingX = 0;
    qreal paddingY = 0;
    qreal marginTop = 0;
    qreal marginBottom = 0;
    qreal borderWidth = 0;
    QColor borderColor = Qt::white;
    qreal radius = 0;
    QColor boxColor = Qt::transparent;
    Appearance::Align textAlign = Appearance::Align::Center;
    bool textShadow = false;
    Anchor anchor = Anchor::Center;
    qreal maxContentHeight = 0; // altura máxima de texto + padding antes de encolher a fonte

    qreal textWidth() const { return width - 2 * (paddingX + borderWidth); }

    static TextBoxStyle from(const PresentationSetting &setting, const QSize &frame);
};

} // namespace fourclip::plugincommon
