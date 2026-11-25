#include "OnAirWatch.h"

#include "PlacarTexts.h"
#include "PluginHost.h"

#include <utility>

namespace fourclip::placar {

OnAirWatch::OnAirWatch(plugin::PluginHost *host, std::function<bool(InputId)> isScoreboard, QObject *parent)
    : QObject(parent)
    , m_host(host)
    , m_isScoreboard(std::move(isScoreboard))
{
    Q_ASSERT(m_host && m_isScoreboard);
    m_timer.setInterval(CheckMs);
    connect(&m_timer, &QTimer::timeout, this, &OnAirWatch::check);
}

QString OnAirWatch::text() const
{
    if (m_names.isEmpty())
        return PlacarTexts::translated(QT_TRANSLATE_NOOP("Placar", "Fora do ar"));
    return PlacarTexts::translated(QT_TRANSLATE_NOOP("Placar", "No ar: %1")).arg(m_names.join(QStringLiteral(", ")));
}

void OnAirWatch::setActive(bool active)
{
    if (active) {
        check();
        m_timer.start();
    } else {
        m_timer.stop();
    }
}

void OnAirWatch::check()
{
    const QStringList names = namesOnAir();
    if (names == m_names)
        return;
    m_names = names;
    emit changed();
}

// Os nomes vêm da grade (InputRef::name), na ordem de importância do inputsLive.
QStringList OnAirWatch::namesOnAir() const
{
    const QList<plugin::InputRef> refs = m_host->inputs();
    QStringList names;
    for (InputId input : m_host->inputsLive()) {
        if (!m_isScoreboard(input))
            continue;
        for (const plugin::InputRef &ref : refs) {
            if (ref.id == input)
                names.append(ref.name);
        }
    }
    return names;
}

} // namespace fourclip::placar
