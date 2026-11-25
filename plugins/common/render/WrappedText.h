#pragma once

#include "PanelStyle.h"

#include <QColor>
#include <QFont>
#include <QPointF>
#include <QString>

#include <memory>

class QPainter;
class QTextLayout;

namespace fourclip::plugincommon {

// Texto quebrado por palavra numa largura fixa, com line-height 1.3 como no panel.html
// (white-space: pre-wrap; overflow-wrap: anywhere).
class WrappedText
{
public:
    // Limites para encolher a fonte até o texto caber (função `fit` do panel.html).
    struct Fit
    {
        int startPixelSize = 0;
        int minPixelSize = 1;
        qreal maxHeight = 0; // altura máxima do texto (sem padding)
    };

    WrappedText(const QString &text, int pixelSize, qreal width);
    // Maior tamanho, de startPixelSize para baixo, em que o texto cabe em maxHeight (ou o mínimo).
    static WrappedText fitted(const QString &text, qreal width, const Fit &fit);

    WrappedText(WrappedText &&) noexcept;
    WrappedText &operator=(WrappedText &&) noexcept;
    ~WrappedText();

    int pixelSize() const { return m_pixelSize; }
    qreal height() const;
    // Desenha a partir de `topLeft`, alinhando cada linha dentro da largura.
    void draw(QPainter &painter, const QPointF &topLeft, Appearance::Align align, const QColor &color) const;

    static QFont lyricFont(int pixelSize);

private:
    void layoutLines();
    qreal lineHeight() const;
    qreal alignedX(qreal naturalWidth, Appearance::Align align) const;

    std::unique_ptr<QTextLayout> m_layout;
    int m_pixelSize = 0;
    qreal m_width = 0;
};

} // namespace fourclip::plugincommon
