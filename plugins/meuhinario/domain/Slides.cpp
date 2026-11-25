#include "Slides.h"

#include <QLatin1Char>
#include <QRegularExpression>
#include <QStringList>

#include <algorithm>

namespace fourclip::meuhinario {

namespace {

constexpr QLatin1Char SongSeparator('\f');
constexpr QLatin1Char ChorusMarker('*');

QString normalizeLineBreaks(QString song)
{
    static const QRegularExpression carriageReturn(QStringLiteral("\\r\\n?"));
    return song.replace(carriageReturn, QStringLiteral("\n"));
}

QStringList verseBlocks(const QString &song)
{
    static const QRegularExpression blankLine(QStringLiteral("\\n[\\t ]*\\n"));
    return normalizeLineBreaks(song).split(blankLine);
}

QStringList nonEmptyLines(const QString &block)
{
    QStringList lines;
    for (const QString &line : block.split(QLatin1Char('\n'))) {
        const QString trimmed = line.trimmed();
        if (!trimmed.isEmpty())
            lines.append(trimmed);
    }
    return lines;
}

bool isChorus(const QStringList &lines)
{
    return std::any_of(lines.cbegin(), lines.cend(), [](const QString &line) { return line.startsWith(ChorusMarker); });
}

QString slideText(const QStringList &lines)
{
    QStringList clean;
    for (const QString &line : lines)
        clean.append(line.startsWith(ChorusMarker) ? line.mid(1) : line);
    return clean.join(QLatin1Char('\n'));
}

// Telas de uma estrofe, numerada `verse`.
QList<Slide> verseSlides(const QStringList &lines, int size, int verse)
{
    const bool chorus = isChorus(lines);
    QList<Slide> slides;
    for (int offset = 0; offset < lines.size(); offset += size)
        slides.append(Slide { slideText(lines.mid(offset, size)), chorus, false, verse, offset });
    return slides;
}

// Telas de uma música; `verse` é o contador de estrofes do hino inteiro e avança aqui.
QList<Slide> songSlides(const QString &song, int size, int &verse)
{
    QList<Slide> slides;
    for (const QString &block : verseBlocks(song)) {
        const QStringList lines = nonEmptyLines(block);
        if (lines.isEmpty())
            continue;
        slides.append(verseSlides(lines, size, verse++));
    }
    if (!slides.isEmpty())
        slides.append(Slide { QString(), false, true, verse++, 0 });
    return slides;
}

} // namespace

QList<Slide> Slides::create(const QString &lyric, int linesPerSlide)
{
    const int size = std::clamp(linesPerSlide, MinLinesPerSlide, MaxLinesPerSlide);
    QList<Slide> slides;
    int verse = 0;
    for (const QString &song : lyric.split(SongSeparator))
        slides.append(songSlides(song, size, verse));
    return slides;
}

int Slides::clampIndex(int index, int count)
{
    return count > 0 ? std::clamp(index, 0, count - 1) : -1;
}

} // namespace fourclip::meuhinario
