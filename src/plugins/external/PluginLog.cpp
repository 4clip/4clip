#include "PluginLog.h"

namespace fourclip {

void PluginLog::append(const QByteArray &output)
{
    m_pending.append(output);
    qsizetype newline = m_pending.indexOf('\n');
    while (newline >= 0) {
        addLine(m_pending.left(newline));
        m_pending.remove(0, newline + 1);
        newline = m_pending.indexOf('\n');
    }
    // Linha sem fim que já passou do limite: entra cortada, o resto é descartado.
    if (m_pending.size() > MaxLineLength * 4) {
        addLine(m_pending);
        m_pending.clear();
    }
}

void PluginLog::flush()
{
    if (!m_pending.isEmpty())
        addLine(m_pending);
    m_pending.clear();
}

void PluginLog::addLine(const QByteArray &line)
{
    QString text = QString::fromUtf8(line);
    if (text.endsWith(QLatin1Char('\r')))
        text.chop(1);
    if (text.size() > MaxLineLength)
        text = text.left(MaxLineLength - 1) + QChar(0x2026);
    m_lines.append(text);
    if (m_lines.size() > MaxLines)
        m_lines.removeFirst();
}

} // namespace fourclip
