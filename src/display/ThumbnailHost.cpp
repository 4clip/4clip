#include "ThumbnailHost.h"

#include "ThumbnailView.h"

namespace take {

ThumbnailHost::ThumbnailHost(Engine *engine, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
{
    Q_ASSERT(engine);
    connect(engine, &Engine::thumbnailReady, this, &ThumbnailHost::deliver);
}

bool ThumbnailHost::available() const
{
    return m_engine && m_engine->supportsThumbnails();
}

bool ThumbnailHost::availableFor(int key) const
{
    if (key == DraftThumbnailKey)
        return m_engine && m_engine->supportsDraftPreview();
    return available();
}

void ThumbnailHost::subscribe(int key, ThumbnailView *view)
{
    QList<QPointer<ThumbnailView>> &views = m_views[key];
    if (views.contains(view))
        return;
    views.append(view);
    if (views.size() == 1)
        publishKeys();
}

void ThumbnailHost::unsubscribe(int key, ThumbnailView *view)
{
    const auto it = m_views.find(key);
    if (it == m_views.end())
        return;
    it->removeAll(view);
    it->removeAll(nullptr);
    if (it->isEmpty()) {
        m_views.erase(it);
        publishKeys();
    }
}

void ThumbnailHost::deliver(int key, const QImage &image)
{
    for (const QPointer<ThumbnailView> &view : m_views.value(key)) {
        if (view)
            view->setImage(image);
    }
}

void ThumbnailHost::publishKeys()
{
    if (available() || availableFor(DraftThumbnailKey))
        m_engine->setThumbnailKeys(m_views.keys());
}

} // namespace take
