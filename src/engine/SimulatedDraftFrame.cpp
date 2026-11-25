#include "SimulatedDraftFrame.h"

#include "BrowserSource.h"
#include "MediaItem.h"

#include <QImageReader>
#include <QPainter>

namespace fourclip {
namespace SimulatedDraftFrame {

namespace {

const QColor DarkBackground(0x15, 0x17, 0x1C); // mesmo fundo do placeholder da grade (VideoView)
const QColor TitleBackground(0x0F, 0x1A, 0x2E);
const QColor SecondaryText(0x9B, 0xA1, 0xAC);
const QColor PrimaryText(0xFF, 0xFF, 0xFF);
const QColor OutlineColor(0x8A, 0x90, 0x9B);
constexpr double CornerScale = 0.25;   // "corner": logo no canto, um quarto da largura
constexpr double SafeMargin = 0.05;    // margem de segurança do quadro (5%)
constexpr double TextWidth = 0.86;

// Proporções do quadro, em fração da altura. O quadro (640 × 360) aparece com uns 300 px de
// largura na coluna do diálogo: textos abaixo de ~0,07 da altura ficam ilegíveis.
constexpr double TitleLabelTop = 0.16;
constexpr double TitleLabelHeight = 0.16;
constexpr double TitleLabelText = 0.07;
constexpr double TitleBodyTop = 0.34;
constexpr double TitleBodyHeight = 0.5;
constexpr double TitleBodyText = 0.1;
// Lower third: faixa de SlideLayouts::LowerThirdBand na cor do VideoView, sobre o preto que a
// libobs mostra no lugar do transparente. Textos maiores que na libobs, pela prévia pequena.
const QColor LowerThirdBand(0x4F, 0x8B, 0xFF);
constexpr double LowerThirdPadding = 0.02;
constexpr double LowerThirdTitleText = 0.06;
constexpr double LowerThirdBodyText = 0.045;
// Moldura de câmera do cartão de fonte: corpo, traço, cantos e lente (sobre a altura do corpo).
constexpr double CameraWidth = 0.2;
constexpr double CameraHeight = 0.136;
constexpr double CameraTop = 0.22;
constexpr double CameraStroke = 0.008;
constexpr double CameraCorner = 0.015;
constexpr double LensScale = 0.42;
constexpr double DetailTop = 0.44;
constexpr double DetailHeight = 0.36;
constexpr double DetailText = 0.09;
// Navegador (AddBrowser): fundo da página (claro) ou "sem fundo" (escuro), janela e endereço.
const QColor PageBackground(0xF3, 0xF4, 0xF6);
const QColor PageText(0x1F, 0x29, 0x37);
const QColor TransparentPageBackground(0x2A, 0x2E, 0x36);
const QColor TransparentPageText(0xC9, 0xCD, 0xD4);
constexpr double WindowBarScale = 0.28; // barra de cima da janela, sobre a altura do corpo

QString setting(const Input &draft, const char *key)
{
    return draft.settings.value(QString::fromLatin1(key)).toString();
}

// Arquivo de imagem que a prévia mostra: o da Imagem, ou o primeiro item da Lista se for imagem.
QString imageFile(const Input &draft)
{
    if (draft.kind == InputKind::Image)
        return setting(draft, "file");
    if (draft.kind != InputKind::List)
        return {};
    const QList<MediaItem> items = MediaItem::fromSettings(draft.settings.value(QStringLiteral("items")).toList());
    if (items.isEmpty() || items.first().type != MediaItem::Type::Image)
        return {};
    return items.first().file;
}

QRectF imageRect(QSizeF image, QSizeF frame, const QString &fit)
{
    if (fit == QLatin1String("fill"))
        return {QPointF(0, 0), frame};
    if (fit == QLatin1String("corner")) {
        const QSizeF size = image.scaled(frame * CornerScale, Qt::KeepAspectRatio);
        const double margin = frame.width() * SafeMargin;
        return {QPointF(frame.width() - size.width() - margin, margin), size};
    }
    const QSizeF size = image.scaled(frame, Qt::KeepAspectRatio);
    return {QPointF((frame.width() - size.width()) / 2, (frame.height() - size.height()) / 2), size};
}

bool drawImage(QPainter &painter, const Input &draft, QSize size)
{
    QImageReader reader(imageFile(draft));
    reader.setAutoTransform(true);
    const QImage image = reader.read();
    if (image.isNull())
        return false;
    painter.fillRect(QRect(QPoint(0, 0), size), Qt::black);
    painter.drawImage(imageRect(image.size(), size, setting(draft, "fit")), image);
    return true;
}

void drawCentered(QPainter &painter, QRectF area, const QString &text, int pixelSize, QColor color)
{
    QFont font = painter.font();
    font.setPixelSize(pixelSize);
    font.setWeight(QFont::DemiBold);
    painter.setFont(font);
    painter.setPen(color);
    painter.drawText(area, Qt::AlignHCenter | Qt::AlignVCenter | Qt::TextWordWrap, text);
}

void drawLowerThirdLine(QPainter &painter, QRectF area, const QString &text, int pixelSize, QFont::Weight weight)
{
    QFont font = painter.font();
    font.setPixelSize(pixelSize);
    font.setWeight(weight);
    painter.setFont(font);
    painter.setPen(PrimaryText);
    painter.drawText(area, Qt::AlignLeft | Qt::AlignVCenter,
                     painter.fontMetrics().elidedText(text, Qt::ElideRight, qRound(area.width())));
}

void drawLowerThird(QPainter &painter, const Input &draft, QSize size)
{
    painter.fillRect(QRect(QPoint(0, 0), size), Qt::black);
    const QRectF unit = SlideLayouts::LowerThirdBand;
    const QRectF band(unit.x() * size.width(), unit.y() * size.height(), unit.width() * size.width(),
                      unit.height() * size.height());
    painter.fillRect(band, LowerThirdBand);
    const double padding = size.width() * LowerThirdPadding;
    const QRectF inner = band.adjusted(padding, 0, -padding, 0);
    const double height = size.height();
    if (draft.slide.body.isEmpty()) {
        drawLowerThirdLine(painter, inner, draft.slide.title, qRound(height * LowerThirdTitleText), QFont::Bold);
        return;
    }
    const QRectF top(inner.x(), inner.y(), inner.width(), inner.height() / 2);
    drawLowerThirdLine(painter, top, draft.slide.title, qRound(height * LowerThirdTitleText), QFont::Bold);
    drawLowerThirdLine(painter, top.translated(0, top.height()), draft.slide.body,
                       qRound(height * LowerThirdBodyText), QFont::DemiBold);
}

void drawTitle(QPainter &painter, const Input &draft, QSize size)
{
    if (draft.slide.layout == SlideLayout::LowerThird) {
        drawLowerThird(painter, draft, size);
        return;
    }
    painter.fillRect(QRect(QPoint(0, 0), size), TitleBackground);
    const double width = size.width() * TextWidth;
    const double left = (size.width() - width) / 2;
    const double height = size.height();
    drawCentered(painter, QRectF(left, height * TitleLabelTop, width, height * TitleLabelHeight),
                 draft.slide.title.toUpper(), qRound(height * TitleLabelText), SecondaryText);
    drawCentered(painter, QRectF(left, height * TitleBodyTop, width, height * TitleBodyHeight), draft.slide.body,
                 qRound(height * TitleBodyText), PrimaryText);
}

// Câmera, tela, vídeo, slides: a moldura de câmera do placeholder e o que foi escolhido.
void drawSourceCard(QPainter &painter, const Input &draft, QSize size)
{
    painter.fillRect(QRect(QPoint(0, 0), size), DarkBackground);
    const double height = size.height();
    const QRectF body(size.width() / 2.0 - height * CameraWidth / 2, height * CameraTop, height * CameraWidth,
                      height * CameraHeight);
    painter.setPen(QPen(OutlineColor, height * CameraStroke));
    painter.drawRoundedRect(body, height * CameraCorner, height * CameraCorner);
    const double lens = body.height() * LensScale;
    painter.drawEllipse(body.center(), lens / 2, lens / 2);
    const double margin = size.width() * (1 - TextWidth) / 2;
    drawCentered(painter, QRectF(margin, height * DetailTop, size.width() - 2 * margin, height * DetailHeight),
                 draft.detail, qRound(height * DetailText), SecondaryText);
}

// Sem motor de verdade não há página: a janela de navegador e o endereço, no fundo que ela teria.
void drawBrowserCard(QPainter &painter, const Input &draft, QSize size)
{
    const bool transparent = BrowserSource::fromSettings(draft.settings).transparent;
    painter.fillRect(QRect(QPoint(0, 0), size), transparent ? TransparentPageBackground : PageBackground);
    const QColor ink = transparent ? TransparentPageText : PageText;
    const double height = size.height();
    const QRectF body(size.width() / 2.0 - height * CameraWidth / 2, height * CameraTop, height * CameraWidth,
                      height * CameraHeight);
    painter.setPen(QPen(ink, height * CameraStroke));
    painter.drawRoundedRect(body, height * CameraCorner, height * CameraCorner);
    const double bar = body.top() + body.height() * WindowBarScale;
    painter.drawLine(QPointF(body.left(), bar), QPointF(body.right(), bar));
    const double margin = size.width() * (1 - TextWidth) / 2;
    drawCentered(painter, QRectF(margin, height * DetailTop, size.width() - 2 * margin, height * DetailHeight),
                 setting(draft, "url"), qRound(height * DetailText), ink);
}

} // namespace

QImage render(const Input &draft, QSize size)
{
    QImage frame(size, QImage::Format_RGB32);
    QPainter painter(&frame);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);
    if (!imageFile(draft).isEmpty() && drawImage(painter, draft, size))
        return frame;
    if (InputKind::isTextBased(draft.kind))
        drawTitle(painter, draft, size);
    else if (draft.kind == InputKind::Browser)
        drawBrowserCard(painter, draft, size);
    else
        drawSourceCard(painter, draft, size);
    return frame;
}

} // namespace SimulatedDraftFrame
} // namespace fourclip
