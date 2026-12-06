#include "ThumbnailHost.h"

#include "ThumbnailView.h"

#include <algorithm>

namespace fourclip {

ThumbnailHost::ThumbnailHost(Engine *engine, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
{
    Q_ASSERT(engine);
    connect(engine, &Engine::thumbnailReady, this, &ThumbnailHost::deliver);
    m_publishTimer.setSingleShot(true);
    m_publishTimer.setInterval(0);
    connect(&m_publishTimer, &QTimer::timeout, this, &ThumbnailHost::publishKeys);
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
        schedulePublish();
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
        schedulePublish();
    }
}

void ThumbnailHost::setRequestedKeys(QObject *owner, const QList<int> &keys)
{
    if (m_requested.contains(owner) && m_requested.value(owner) == keys)
        return;
    if (!m_requested.contains(owner))
        connect(owner, &QObject::destroyed, this, [this, owner] {
            if (m_requested.remove(owner) > 0)
                publishKeys();
        });
    m_requested.insert(owner, keys); // fica mesmo vazia: a ligação com destroyed é uma só
    publishKeys();
}

void ThumbnailHost::deliver(int key, const QImage &image)
{
    emit frameReady(key, image);
    for (const QPointer<ThumbnailView> &view : m_views.value(key)) {
        if (view)
            view->setImage(image);
    }
}

void ThumbnailHost::schedulePublish()
{
    if (!m_publishTimer.isActive())
        m_publishTimer.start();
}

// Pedidos de fora (snapshots da API) saem na hora e levam junto o que as views tinham pendente.
void ThumbnailHost::publishKeys()
{
    m_publishTimer.stop();
    if (!available() && !availableFor(DraftThumbnailKey))
        return;
    QList<int> keys = m_views.keys();
    for (const QList<int> &requested : std::as_const(m_requested)) {
        for (int key : requested) {
            if (!keys.contains(key))
                keys.append(key);
        }
    }
    std::sort(keys.begin(), keys.end());
    if (keys == m_published)
        return;
    m_published = keys;
    m_engine->setThumbnailKeys(keys);
}

} // namespace fourclip
