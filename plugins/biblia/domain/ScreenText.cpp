#include "ScreenText.h"

#include "ReferenceFormat.h"

namespace fourclip::biblia {

ScreenText ScreenText::of(const BibleScreen &screen, const QString &bookName, int chapter, const QString &abbreviation,
    const DisplayStyle &style)
{
    QString label = ReferenceFormat::full(bookName, chapter, screen.firstVerse, screen.lastVerse);
    if (style.showVersion)
        label = ReferenceFormat::withVersion(label, abbreviation);
    if (screen.parts > 1)
        label = QStringLiteral("%1 · %2/%3").arg(label, QString::number(screen.part + 1), QString::number(screen.parts));
    if (style.reference == DisplayStyle::ReferencePlace::Top)
        return {QStringLiteral("%1\n\n%2").arg(label, screen.body), QString()};
    return {screen.body, label};
}

} // namespace fourclip::biblia
