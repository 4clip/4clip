#include "SearchText.h"

namespace airo::plugincommon::SearchText {

QString normalize(const QString &text)
{
    const QString decomposed = text.normalized(QString::NormalizationForm_D);
    QString plain;
    plain.reserve(decomposed.size());
    for (const QChar c : decomposed) {
        if (c.category() == QChar::Mark_NonSpacing)
            continue;
        plain.append(c.isLetterOrNumber() ? c.toCaseFolded() : QLatin1Char(' '));
    }
    return plain.simplified();
}

} // namespace airo::plugincommon::SearchText
