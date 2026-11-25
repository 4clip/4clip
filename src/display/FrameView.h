#pragma once

#include <QPointF>
#include <QPointer>
#include <QQuickPaintedItem>
#include <QRectF>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class ColorPickerController;

// Quadro parado do conta-gotas (o quadro cru de App.colorPicker), centralizado com faixas
// pretas como as miniaturas. Converte o clique em fração do quadro para o pick().
class FrameView : public QQuickPaintedItem
{
    Q_OBJECT
    QML_ELEMENT
    Q_MOC_INCLUDE("ColorPickerController.h")
    Q_PROPERTY(fourclip::ColorPickerController *picker READ picker WRITE setPicker NOTIFY pickerChanged)

public:
    explicit FrameView(QQuickItem *parent = nullptr);

    ColorPickerController *picker() const { return m_picker; }
    void setPicker(ColorPickerController *picker);

    void paint(QPainter *painter) override;
    // Ponto do item -> fração do quadro (0 a 1 nos dois eixos); (-1, -1) fora da imagem.
    Q_INVOKABLE QPointF framePointAt(qreal x, qreal y) const;

    // Onde um quadro de `frame` cabe inteiro em `area`, centralizado (vazio sem quadro).
    static QRectF letterbox(QSizeF frame, QSizeF area);

signals:
    void pickerChanged();

private:
    QRectF imageRect() const;

    QPointer<ColorPickerController> m_picker;
    QMetaObject::Connection m_frameConnection;
};

} // namespace fourclip
