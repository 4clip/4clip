#include "BarPainter.h"

#include "ClockText.h"

#include <QFontDatabase>
#include <QFontMetricsF>
#include <QPainter>

namespace fourclip::placar {

namespace {

constexpr int StripeWidth = 8;
constexpr int CellPadding = 14;
constexpr int MinNumberWidth = 44;
constexpr int NameFontPixels = 26;
constexpr int NumberFontPixels = 34;
constexpr int SetFontPixels = 26;
constexpr int NoteFontPixels = 14;
constexpr int NoteHeight = 18;
constexpr int Alpha = 235;

QColor panelFill() { return QColor(17, 24, 39, Alpha); }
QColor clockFill() { return QColor(31, 41, 55, Alpha); }
QColor periodFill() { return QColor(55, 65, 81, Alpha); }
QColor addedFill() { return QColor(250, 204, 21, Alpha); }
QColor brightInk() { return QColor(Qt::white); }
QColor pausedInk() { return QColor(156, 163, 175); } // relógio parado: números em cinza claro
QColor addedInk() { return QColor(17, 24, 39); }

QFont nameFont(int pixels)
{
    QFont font;
    font.setPixelSize(pixels);
    font.setBold(true);
    return font;
}

QFont numberFont(int pixels)
{
    QFont font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    font.setPixelSize(pixels);
    font.setBold(true);
    return font;
}

struct BarCell
{
    QString text;
    QFont font;
    QColor ink;
    QColor fill;
    qreal width = 0;
    QString note; // linha pequena embaixo (pênaltis)
};

BarCell textCell(const QString &text, const QFont &font, const QColor &fill, const QColor &ink = brightInk())
{
    const qreal advance = QFontMetricsF(font).horizontalAdvance(text) + 2 * CellPadding;
    return BarCell {text, font, ink, fill, advance, {}};
}

BarCell numberCell(int value, const QFont &font, const QString &note = {})
{
    BarCell cell = textCell(QString::number(value), font, panelFill());
    cell.width = qMax<qreal>(cell.width, MinNumberWidth);
    cell.note = note;
    return cell;
}

BarCell stripe(const QColor &color)
{
    return BarCell {{}, {}, {}, color, StripeWidth, {}};
}

// Linhas de células e, à direita, uma célula que ocupa todas as linhas (vôlei: o set).
struct BarLayout
{
    QList<QList<BarCell>> rows;
    BarCell side;
    qreal rowHeight = BarPainter::RowHeight;

    qreal width() const
    {
        qreal total = side.width;
        for (const BarCell &cell : rows.value(0))
            total += cell.width;
        return total;
    }
    qreal height() const { return rows.size() * rowHeight; }
};

QString shootoutNote(const ScoreboardView &view, Side side)
{
    return view.showsShootout ? QStringLiteral("(%1)").arg(view.team(side).score.shootout) : QString();
}

QList<BarCell> clockCells(const ScoreboardView &view)
{
    QList<BarCell> cells;
    const QFont label = nameFont(NameFontPixels);
    if (view.clockVisible) {
        const QColor ink = view.running ? brightInk() : pausedInk();
        cells.append(textCell(ClockText::of(view.clockMs), numberFont(NumberFontPixels), clockFill(), ink));
    }
    if (view.added > 0)
        cells.append(textCell(QStringLiteral("+%1").arg(view.added), label, addedFill(), addedInk()));
    if (!view.periodShort.isEmpty())
        cells.append(textCell(view.periodShort, label, periodFill()));
    return cells;
}

// ■ SED │ 2 │ × │ 1 │ VNV ■ │ 67:12 │ +3 │ 2T
BarLayout singleRow(const ScoreboardView &view)
{
    const QFont label = nameFont(NameFontPixels);
    const QFont number = numberFont(NumberFontPixels);
    const TeamView &home = view.team(Side::Home);
    const TeamView &away = view.team(Side::Away);
    QList<BarCell> cells {
        stripe(home.color),
        textCell(home.shortName, label, panelFill()),
        numberCell(home.score.points, number, shootoutNote(view, Side::Home)),
        textCell(QStringLiteral("×"), label, panelFill(), pausedInk()),
        numberCell(away.score.points, number, shootoutNote(view, Side::Away)),
        textCell(away.shortName, label, panelFill()),
        stripe(away.color),
    };
    cells.append(clockCells(view));
    return BarLayout {{cells}, BarCell {}, BarPainter::RowHeight};
}

QList<BarCell> setRow(const TeamView &team)
{
    const QFont label = nameFont(SetFontPixels);
    const QFont number = numberFont(SetFontPixels);
    return {stripe(team.color), textCell(team.shortName, label, panelFill()), numberCell(team.score.sets, number),
            numberCell(team.score.points, number)};
}

// As colunas das duas linhas ficam com a mesma largura (a maior delas).
void alignColumns(QList<QList<BarCell>> &rows)
{
    for (qsizetype column = 0; column < rows.value(0).size(); ++column) {
        qreal widest = 0;
        for (const QList<BarCell> &row : rows)
            widest = qMax(widest, row.at(column).width);
        for (QList<BarCell> &row : rows)
            row[column].width = widest;
    }
}

// ■ SED │ 1 │ 18 │ SET 3
// ■ VNV │ 2 │ 21 │
BarLayout setRows(const ScoreboardView &view)
{
    QList<QList<BarCell>> rows {setRow(view.team(Side::Home)), setRow(view.team(Side::Away))};
    alignColumns(rows);
    const BarCell side = view.periodShort.isEmpty() ? BarCell {}
                                                    : textCell(view.periodShort, nameFont(SetFontPixels), periodFill());
    return BarLayout {rows, side, BarPainter::SetRowHeight};
}

BarLayout layoutOf(const ScoreboardView &view)
{
    return view.usesSets ? setRows(view) : singleRow(view);
}

// Canto de cima da caixa, em medidas de referência (altura 1080).
QPointF originOf(const BarLayout &layout, ScoreboardLook::Corner corner, qreal referenceWidth)
{
    switch (corner) {
    case ScoreboardLook::Corner::TopLeft: return {qreal(BarPainter::SideMargin), qreal(BarPainter::TopMargin)};
    case ScoreboardLook::Corner::TopCenter:
        return {(referenceWidth - layout.width()) / 2, qreal(BarPainter::TopMargin)};
    case ScoreboardLook::Corner::TopRight:
        return {referenceWidth - BarPainter::SideMargin - layout.width(), qreal(BarPainter::TopMargin)};
    }
    return {qreal(BarPainter::SideMargin), qreal(BarPainter::TopMargin)};
}

qreal scaleOf(QSize size)
{
    return size.height() / qreal(BarPainter::ReferenceHeight);
}

void drawCell(QPainter &painter, const BarCell &cell, const QRectF &rect)
{
    if (cell.width <= 0)
        return;
    painter.fillRect(rect, cell.fill);
    if (cell.text.isEmpty())
        return;
    QRectF textRect = rect;
    painter.setPen(cell.ink);
    if (!cell.note.isEmpty()) {
        textRect.setBottom(rect.bottom() - NoteHeight);
        painter.setFont(nameFont(NoteFontPixels));
        painter.drawText(QRectF(rect.left(), textRect.bottom(), rect.width(), NoteHeight), Qt::AlignCenter, cell.note);
    }
    painter.setFont(cell.font);
    painter.drawText(textRect, Qt::AlignCenter, cell.text);
}

void drawLayout(QPainter &painter, const BarLayout &layout, QPointF origin)
{
    qreal y = origin.y();
    for (const QList<BarCell> &row : layout.rows) {
        qreal x = origin.x();
        for (const BarCell &cell : row) {
            drawCell(painter, cell, QRectF(x, y, cell.width, layout.rowHeight));
            x += cell.width;
        }
        y += layout.rowHeight;
    }
    const qreal sideX = origin.x() + layout.width() - layout.side.width;
    drawCell(painter, layout.side, QRectF(sideX, origin.y(), layout.side.width, layout.height()));
}

} // namespace

QRect BarPainter::box(const ScoreboardView &view, ScoreboardLook::Corner corner, QSize size)
{
    if (size.isEmpty())
        return {};
    const qreal scale = scaleOf(size);
    const BarLayout layout = layoutOf(view);
    const QPointF origin = originOf(layout, corner, size.width() / scale);
    const QRectF reference(origin, QSizeF(layout.width(), layout.height()));
    return QRectF(reference.topLeft() * scale, reference.size() * scale).toAlignedRect();
}

QImage BarPainter::render(const ScoreboardView &view, ScoreboardLook::Corner corner, QSize size)
{
    QImage image(size, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    if (size.isEmpty())
        return image;
    const qreal scale = scaleOf(size);
    const BarLayout layout = layoutOf(view);
    QPainter painter(&image);
    painter.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    painter.scale(scale, scale);
    drawLayout(painter, layout, originOf(layout, corner, size.width() / scale));
    return image;
}

} // namespace fourclip::placar
