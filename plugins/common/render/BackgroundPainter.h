#pragma once

#include "PanelStyle.h"

#include <QImage>
#include <QString>

class QPainter;
class QRectF;

namespace fourclip::plugincommon {

// Fundo da tela em tela cheia: cor da configuração ou imagem de fundo (cover/contain e posição
// vertical), como o #stage do panel.html. Guarda a última imagem lida do disco.
class BackgroundPainter
{
public:
    static inline const QColor DefaultColor = QColor(0x14, 0x29, 0x21);

    void paint(QPainter &painter, const QRectF &frame, const PresentationSetting &setting);
    // Só a imagem de fundo, sem a cor por baixo (fundo transparente).
    void paintImage(QPainter &painter, const QRectF &frame, const PresentationSetting &setting);

private:
    const QImage &imageFor(const PresentationSetting &setting);
    static QRectF imageRect(const QSizeF &image, const QRectF &frame, const Appearance *appearance);

    QString m_imageFile;
    QImage m_image;
};

} // namespace fourclip::plugincommon
