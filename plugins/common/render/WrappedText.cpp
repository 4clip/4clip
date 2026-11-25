#include "WrappedText.h"

#include <QPainter>
#include <QStringList>
#include <QTextLayout>
#include <QTextOption>

#include <algorithm>

namespace fourclip::plugincommon {

namespace {

constexpr qreal LineHeightFactor = 1.3;

QString withLineSeparators(QString text)
{
    return text.replace(QLatin1Char('\n'), QChar::LineSeparator);
}

} // namespace

WrappedText::WrappedText(const QString &text, int pixelSize, qreal width)
    : m_layout(std::make_unique<QTextLayout>(withLineSeparators(text), lyricFont(pixelSize)))
    , m_pixelSize(pixelSize)
    , m_width(std::max<qreal>(1, width))
{
    layoutLines();
}

WrappedText::WrappedText(WrappedText &&) noexcept = default;
WrappedText &WrappedText::operator=(WrappedText &&) noexcept = default;
WrappedText::~WrappedText() = default;

WrappedText WrappedText::fitted(const QString &text, qreal width, const Fit &fit)
{
    WrappedText wrapped(text, fit.startPixelSize, width);
    while (wrapped.height() > fit.maxHeight && wrapped.pixelSize() > fit.minPixelSize)
        wrapped = WrappedText(text, wrapped.pixelSize() - 1, width);
    return wrapped;
}

QFont WrappedText::lyricFont(int pixelSize)
{
    QFont font(QStringList { QStringLiteral("Arial"), QStringLiteral("Helvetica") });
    font.setStyleHint(QFont::SansSerif);
    font.setWeight(QFont::DemiBold);
    font.setPixelSize(std::max(1, pixelSize));
    return font;
}

qreal WrappedText::height() const
{
    return m_layout->lineCount() * lineHeight();
}

void WrappedText::draw(QPainter &painter, const QPointF &topLeft, Appearance::Align align, const QColor &color) const
{
    painter.save();
    painter.setPen(color);
    for (int index = 0; index < m_layout->lineCount(); ++index) {
        QTextLine line = m_layout->lineAt(index);
        // Meia entrelinha acima, como o CSS centraliza o glifo na caixa de linha.
        const qreal halfLeading = (lineHeight() - line.height()) / 2;
        line.setPosition(QPointF(alignedX(line.naturalTextWidth(), align), index * lineHeight() + halfLeading));
    }
    m_layout->draw(&painter, topLeft);
    painter.restore();
}

void WrappedText::layoutLines()
{
    QTextOption option;
    option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    m_layout->setTextOption(option);
    m_layout->beginLayout();
    for (QTextLine line = m_layout->createLine(); line.isValid(); line = m_layout->createLine())
        line.setLineWidth(m_width);
    m_layout->endLayout();
}

qreal WrappedText::lineHeight() const
{
    return m_pixelSize * LineHeightFactor;
}

qreal WrappedText::alignedX(qreal naturalWidth, Appearance::Align align) const
{
    switch (align) {
    case Appearance::Align::Left: return 0;
    case Appearance::Align::Right: return m_width - naturalWidth;
    case Appearance::Align::Center: break;
    }
    return (m_width - naturalWidth) / 2;
}

} // namespace fourclip::plugincommon
