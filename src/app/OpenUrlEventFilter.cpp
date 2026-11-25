#include "OpenUrlEventFilter.h"

#include <QFileOpenEvent>

#include <utility>

namespace fourclip {

OpenUrlEventFilter::OpenUrlEventFilter(QObject *parent)
    : QObject(parent)
{
}

void OpenUrlEventFilter::setHandler(Handler handler)
{
    m_handler = std::move(handler);
    if (!m_handler)
        return;
    const QList<QUrl> pending = std::exchange(m_pending, {});
    for (const QUrl &url : pending)
        m_handler(url);
}

bool OpenUrlEventFilter::eventFilter(QObject *watched, QEvent *event)
{
    Q_UNUSED(watched)
    if (event->type() != QEvent::FileOpen)
        return false;
    const QUrl url = static_cast<QFileOpenEvent *>(event)->url();
    if (url.scheme().compare(QLatin1String("fourclip"), Qt::CaseInsensitive) != 0)
        return false; // arquivos abertos pelo Finder não são daqui
    deliver(url);
    return true;
}

void OpenUrlEventFilter::deliver(const QUrl &url)
{
    if (!url.isValid())
        return;
    if (m_handler)
        m_handler(url);
    else if (m_pending.size() < MaxPending)
        m_pending.append(url);
}

} // namespace fourclip
