#include "FullScreenPainter.h"

#include "ClockText.h"
#include "TeamColors.h"

#include <QFontDatabase>
#include <QFontMetricsF>
#include <QPainter>
#include <QStringList>

namespace fourclip::placar {

namespace {

constexpr qreal ReferenceHeight = 1080;
constexpr qreal ColumnMargin = 0.08; // fração da largura
constexpr qreal ColumnWidth = 0.38;
constexpr qreal PeriodTop = 80;
constexpr qreal PeriodHeight = 90;
constexpr qreal NameTop = 220;
constexpr qreal NameHeight = 120;
constexpr qreal PointsTop = 360;
constexpr qreal PointsHeight = 300;
constexpr qreal DetailTop = 670;
constexpr qreal DetailHeight = 70;
constexpr qreal ClockTop = 800;
constexpr qreal ClockHeight = 150;
constexpr qreal SetDot = 28;
constexpr qreal NamePadding = 24;
constexpr qreal AddedGap = 24;
constexpr qreal AddedWidth = 200;

QColor background() { return QColor(11, 15, 25); }
QColor softInk() { return QColor(209, 213, 219); }
QColor pausedInk() { return QColor(156, 163, 175); }
QColor addedInk() { return QColor(250, 204, 21); }

QFont boldFont(QFont value, int pixels)
{
    value.setPixelSize(pixels);
    value.setBold(true);
    return value;
}

QFont labelFont(int pixels)
{
    return boldFont(QFont(), pixels);
}

QFont numberFont(int pixels)
{
    return boldFont(QFontDatabase::systemFont(QFontDatabase::FixedFont), pixels);
}

void drawText(QPainter &painter, const QRectF &rect, const QString &text, const QFont &textFont, const QColor &ink)
{
    painter.setFont(textFont);
    painter.setPen(ink);
    painter.drawText(rect, Qt::AlignCenter, QFontMetricsF(textFont).elidedText(text, Qt::ElideRight, rect.width()));
}

void drawSetDots(QPainter &painter, const QRectF &rect, int sets)
{
    const qreal gap = SetDot / 2;
    const qreal total = sets * SetDot + (sets - 1) * gap;
    qreal x = rect.center().x() - total / 2;
    painter.setPen(Qt::NoPen);
    painter.setBrush(softInk());
    for (int index = 0; index < sets; ++index, x += SetDot + gap)
        painter.drawEllipse(QRectF(x, rect.center().y() - SetDot / 2, SetDot, SetDot));
}

// `column`: a faixa horizontal do time (só left e width contam).
void drawTeam(QPainter &painter, const ScoreboardView &view, Side side, const QRectF &column)
{
    const qreal left = column.left();
    const qreal width = column.width();
    const TeamView &team = view.team(side);
    const QRectF block(left, NameTop, width, NameHeight);
    painter.fillRect(block, team.color);
    drawText(painter, block.adjusted(NamePadding, 0, -NamePadding, 0), team.name, labelFont(52),
             TeamColors::textOn(team.color));
    drawText(painter, QRectF(left, PointsTop, width, PointsHeight), QString::number(team.score.points), numberFont(260),
             Qt::white);
    const QRectF detail(left, DetailTop, width, DetailHeight);
    if (view.usesSets)
        drawSetDots(painter, detail, team.score.sets);
    else if (view.showsShootout)
        drawText(painter, detail, QStringLiteral("(%1)").arg(team.score.shootout), numberFont(56), softInk());
}

QString setList(const QList<SetScore> &sets)
{
    QStringList parts;
    for (const SetScore &set : sets)
        parts.append(QStringLiteral("%1–%2").arg(set.home).arg(set.away));
    return parts.join(QStringLiteral(" · "));
}

void drawBottom(QPainter &painter, const ScoreboardView &view, qreal width)
{
    const QRectF bottom(0, ClockTop, width, ClockHeight);
    if (view.usesSets) {
        drawText(painter, bottom, setList(view.setScores), numberFont(48), softInk());
        return;
    }
    if (!view.clockVisible)
        return;
    const QString clock = ClockText::of(view.clockMs);
    drawText(painter, bottom, clock, numberFont(120), view.running ? QColor(Qt::white) : pausedInk());
    if (view.added <= 0)
        return;
    const qreal clockWidth = QFontMetricsF(numberFont(120)).horizontalAdvance(clock);
    const QRectF added(width / 2 + clockWidth / 2 + AddedGap, ClockTop, AddedWidth, ClockHeight);
    painter.setFont(labelFont(64));
    painter.setPen(addedInk());
    painter.drawText(added, Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("+%1").arg(view.added));
}

} // namespace

QImage FullScreenPainter::render(const ScoreboardView &view, QSize size)
{
    QImage image(size, QImage::Format_ARGB32_Premultiplied);
    image.fill(background());
    if (size.isEmpty())
        return image;
    const qreal scale = size.height() / ReferenceHeight;
    const qreal width = size.width() / scale;
    QPainter painter(&image);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    painter.scale(scale, scale);
    drawText(painter, QRectF(0, PeriodTop, width, PeriodHeight), view.periodLabel, labelFont(56), softInk());
    drawTeam(painter, view, Side::Home, QRectF(width * ColumnMargin, 0, width * ColumnWidth, ReferenceHeight));
    drawTeam(painter, view, Side::Away,
             QRectF(width * (1 - ColumnMargin - ColumnWidth), 0, width * ColumnWidth, ReferenceHeight));
    drawText(painter, QRectF(0, PointsTop, width, PointsHeight), QStringLiteral("×"), labelFont(120), pausedInk());
    drawBottom(painter, view, width);
    return image;
}

} // namespace fourclip::placar
