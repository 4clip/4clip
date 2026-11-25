#pragma once

#include "TextBoxStyle.h"

#include <QColor>
#include <QRectF>
#include <QString>

class QPainter;

namespace fourclip::plugincommon {

class WrappedText;

// Desenha a caixa da letra (fundo, borda, texto e sombra) no quadro, encolhendo a fonte até o
// texto caber na altura máxima do estilo.
class TextBoxPainter
{
public:
    struct Text
    {
        QString content;
        QColor color;
        int fontSize = 0; // px em 1920, antes da escala
    };

    explicit TextBoxPainter(const TextBoxStyle &style);

    // Área da caixa no quadro para um texto com aquela altura.
    QRectF boxRect(const QRectF &frame, qreal textHeight) const;
    // Devolve o retângulo da caixa desenhada.
    QRectF paint(QPainter &painter, const QRectF &frame, const Text &text) const;

private:
    WrappedText layout(const QRectF &frame, const Text &text) const;
    void paintBox(QPainter &painter, const QRectF &box) const;
    void paintShadow(QPainter &painter, const WrappedText &wrapped, const QPointF &topLeft) const;

    TextBoxStyle m_style;
};

} // namespace fourclip::plugincommon
