#pragma once

#include "Engine.h"
#include "VideoTarget.h"

#include <QImage>
#include <QPointer>
#include <QQuickItem>
#include <QtQml/qqmlregistration.h>

class QSGImageNode;

namespace fourclip {

class ThumbnailHost;

// Mostra a miniatura de um input, do preview ou do program como um item QML comum:
// rola, recorta e fica por baixo dos selos como qualquer outro item. Enquanto não
// houver quadro (motor simulado, primeiros instantes), não desenha nada e o
// placeholder que estiver por baixo aparece.
class ThumbnailView : public QQuickItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_MOC_INCLUDE("ThumbnailHost.h")

    Q_PROPERTY(fourclip::ThumbnailHost *host READ host WRITE setHost NOTIFY hostChanged)
    Q_PROPERTY(fourclip::VideoTarget::Value target READ target WRITE setTarget NOTIFY targetChanged)
    Q_PROPERTY(int inputId READ inputId WRITE setInputId NOTIFY inputIdChanged)
    Q_PROPERTY(bool hasImage READ hasImage NOTIFY hasImageChanged)

public:
    explicit ThumbnailView(QQuickItem *parent = nullptr);
    ~ThumbnailView() override;

    ThumbnailHost *host() const { return m_host; }
    void setHost(ThumbnailHost *host);
    VideoTarget::Value target() const { return m_target; }
    void setTarget(VideoTarget::Value target);
    int inputId() const { return m_inputId; }
    void setInputId(int inputId);
    bool hasImage() const { return !m_image.isNull(); }

    // Chamado pelo ThumbnailHost quando chega um quadro novo.
    void setImage(const QImage &image);

signals:
    void hostChanged();
    void targetChanged();
    void inputIdChanged();
    void hasImageChanged();

protected:
    QSGNode *updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *data) override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;

private:
    QSGImageNode *createNode();
    void updateTexture(QSGImageNode *node) const;
    void resubscribe();
    void unsubscribeCurrent();
    bool wantsFrames() const;
    int currentKey() const;
    QRectF letterboxedRect() const;

    QPointer<ThumbnailHost> m_host;
    VideoTarget::Value m_target = VideoTarget::Input;
    int m_inputId = NoInput;
    int m_subscribedKey = 0;
    bool m_subscribed = false;
    QImage m_image;
    bool m_textureDirty = false;
    bool m_reusesTexture = false; // só na thread do scene graph (createNode, updateTexture)
};

} // namespace fourclip
