#include "BibleSlides.h"

namespace fourclip::biblia::BibleSlides {

namespace {

// Índice (em QChar) do começo de cada ponto de código, mais o tamanho do texto no fim.
QList<qsizetype> codePointStarts(const QString &text)
{
    QList<qsizetype> starts;
    starts.reserve(text.size() + 1);
    for (qsizetype i = 0; i < text.size(); ++i) {
        starts.append(i);
        if (text.at(i).isHighSurrogate() && i + 1 < text.size() && text.at(i + 1).isLowSurrogate())
            ++i;
    }
    starts.append(text.size());
    return starts;
}

qsizetype lengthOf(const QString &text)
{
    return codePointStarts(text).size() - 1;
}

// Quantos pontos de código, a partir de `from`, vão no próximo pedaço.
qsizetype cutAt(const QString &text, const QList<qsizetype> &starts, qsizetype from, int budget)
{
    for (qsizetype i = budget; i > budget / 2; --i) {
        if (text.at(starts.at(from + i - 1)).isSpace())
            return i;
    }
    return budget;
}

BibleScreen screenOf(const Verse &verse, const QString &piece, int part, int parts)
{
    return {verse.label() + QLatin1Char(' ') + piece, piece, verse.number, verse.end, part, parts};
}

void appendVerse(BibleScreen &screen, const Verse &verse)
{
    if (screen.body.isEmpty()) {
        screen = screenOf(verse, verse.text, 0, 1);
        return;
    }
    screen.body += QLatin1Char(' ') + verse.label() + QLatin1Char(' ') + verse.text;
    screen.sourceText += verse.text;
    screen.lastVerse = verse.end;
}

QList<BibleScreen> versePieces(const Verse &verse, bool split)
{
    const QStringList pieces = split ? splitText(verse.text, Budget) : QStringList{verse.text};
    QList<BibleScreen> screens;
    for (qsizetype i = 0; i < pieces.size(); ++i)
        screens.append(screenOf(verse, pieces.at(i), int(i), int(pieces.size())));
    return screens;
}

// Versículos inteiros juntos enquanto couberem; um versículo maior que o orçamento fica sozinho.
QList<BibleScreen> grouped(const QList<Verse> &verses, bool split)
{
    QList<BibleScreen> screens;
    BibleScreen current;
    qsizetype used = 0;
    for (const Verse &verse : verses) {
        const qsizetype length = lengthOf(verse.text);
        if (!current.body.isEmpty() && used + length > Budget) {
            screens.append(current);
            current = {};
            used = 0;
        }
        if (length > Budget) {
            screens.append(versePieces(verse, split));
            continue;
        }
        appendVerse(current, verse);
        used += length;
    }
    if (!current.body.isEmpty())
        screens.append(current);
    return screens;
}

} // namespace

QStringList splitText(const QString &text, int budget)
{
    if (budget <= 0)
        return {text};
    const QList<qsizetype> starts = codePointStarts(text);
    const qsizetype count = starts.size() - 1;
    QStringList pieces;
    qsizetype from = 0;
    while (count - from > budget) {
        const qsizetype cut = cutAt(text, starts, from, budget);
        pieces.append(text.mid(starts.at(from), starts.at(from + cut) - starts.at(from)));
        from += cut;
    }
    if (from < count)
        pieces.append(text.mid(starts.at(from)));
    return pieces;
}

QList<BibleScreen> create(const QList<Verse> &verses, bool split, bool oneVerse)
{
    QList<Verse> withText;
    for (const Verse &verse : verses) {
        if (!verse.isBlank())
            withText.append(verse);
    }
    if (!oneVerse)
        return grouped(withText, split);
    QList<BibleScreen> screens;
    for (const Verse &verse : withText)
        screens.append(versePieces(verse, split));
    return screens;
}

} // namespace fourclip::biblia::BibleSlides
