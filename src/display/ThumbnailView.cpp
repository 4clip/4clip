#include "ThumbnailView.h"

#include "ThumbnailHost.h"
#include "ThumbnailTexture.h"

#include <QQuickWindow>
#include <QSGImageNode>
#include <QSGRendererInterface>

#include <algorithm>

namespace fourclip {

ThumbnailView::ThumbnailView(QQuickItem *parent)
    : QQuickItem(parent)
{
    setFlag(ItemHasContents, true);
}

ThumbnailView::~ThumbnailView()
{
    unsubscribeCurrent();
}

void ThumbnailView::setHost(ThumbnailHost *host)
{
    if (m_host == host)
        return;
    unsubscribeCurrent();
    m_host = host;
    emit hostChanged();
    resubscribe();
}

void ThumbnailView::setTarget(VideoTarget::Value target)
{
    if (m_target == target)
        return;
    m_target = target;
    emit targetChanged();
    resubscribe();
}

void ThumbnailView::setInputId(int inputId)
{
    if (m_inputId == inputId)
        return;
    m_inputId = inputId;
    emit inputIdChanged();
    if (m_target == VideoTarget::Input)
        resubscribe();
}

void ThumbnailView::setImage(const QImage &image)
{
    const bool hadImage = hasImage();
    m_image = image;
    m_textureDirty = true;
    if (hadImage != hasImage())
        emit hasImageChanged();
    update();
}

QSGNode *ThumbnailView::updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *)
{
    if (m_image.isNull() || width() <= 0 || height() <= 0) {
        delete oldNode;
        return nullptr;
    }

    auto *node = oldNode ? static_cast<QSGImageNode *>(oldNode) : createNode();
    if (m_textureDirty) {
        updateTexture(node);
        m_textureDirty = false;
    }
    node->setRect(letterboxedRect());
    return node;
}

QSGImageNode *ThumbnailView::createNode()
{
    QSGImageNode *node = window()->createImageNode();
    node->setOwnsTexture(true);
    node->setFiltering(QSGTexture::Linear);
    m_reusesTexture = QSGRendererInterface::isApiRhiBased(window()->rendererInterface()->graphicsApi());
    if (m_reusesTexture) {
        auto *texture = new ThumbnailTexture;
        texture->setImage(m_image); // o tamanho antes de setTexture, que monta a geometria com ele
        node->setTexture(texture);
    }
    m_textureDirty = true;
    return node;
}

// Com o QRhi, a mesma textura recebe os pixels novos (ThumbnailTexture) e o recorte acompanha o
// tamanho. No desenho por software do Qt Quick (sem QRhi), uma textura nova por quadro, como antes.
void ThumbnailView::updateTexture(QSGImageNode *node) const
{
    if (!m_reusesTexture) {
        node->setTexture(window()->createTextureFromImage(m_image));
        return;
    }
    static_cast<ThumbnailTexture *>(node->texture())->setImage(m_image);
    node->setSourceRect(QRectF(QPointF(0, 0), QSizeF(m_image.size())));
    node->markDirty(QSGNode::DirtyMaterial);
}

void ThumbnailView::itemChange(ItemChange change, const ItemChangeData &value)
{
    QQuickItem::itemChange(change, value);
    if (change == ItemVisibleHasChanged || change == ItemSceneChange)
        resubscribe();
}

void ThumbnailView::resubscribe()
{
    unsubscribeCurrent();
    if (!wantsFrames())
        return;
    m_subscribedKey = currentKey();
    m_subscribed = true;
    m_host->subscribe(m_subscribedKey, this);
}

void ThumbnailView::unsubscribeCurrent()
{
    if (!m_subscribed)
        return;
    if (m_host)
        m_host->unsubscribe(m_subscribedKey, this);
    m_subscribed = false;
    if (!m_image.isNull()) {
        m_image = {};
        emit hasImageChanged();
        update();
    }
}

bool ThumbnailView::wantsFrames() const
{
    return m_host && m_host->availableFor(currentKey()) && window() && isVisible()
        && (m_target != VideoTarget::Input || m_inputId != NoInput);
}

int ThumbnailView::currentKey() const
{
    return thumbnailKey(VideoTarget::toDisplayTarget(m_target, m_inputId));
}

QRectF ThumbnailView::letterboxedRect() const
{
    const QSizeF image = m_image.size();
    const qreal scale = std::min(width() / image.width(), height() / image.height());
    const QSizeF size = image * scale;
    return {(width() - size.width()) / 2, (height() - size.height()) / 2, size.width(), size.height()};
}

} // namespace fourclip
