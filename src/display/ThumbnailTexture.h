#pragma once

#include <QImage>
#include <QSGTexture>

class QRhiTexture;

namespace fourclip {

// Textura de GPU de uma ThumbnailView, reaproveitada de um quadro para o outro. Com um painel
// aberto por cima, cada monitor recebe ~30 miniaturas por segundo; criar uma textura nova a cada
// uma (createTextureFromImage) alocava e soltava memória de vídeo sem parar, e no notebook da
// igreja a GPU integrada divide a memória com o sistema. Agora o mesmo tamanho só recebe os
// pixels novos; tamanho novo (monitor redimensionado, formato do projeto) cria outra.
//
// Usa o QRhi (rhi/qrhi.h, Qt6::GuiPrivate): é a única forma de atualizar uma textura do scene
// graph sem criá-la de novo. Só o básico dele: criar textura, enviar imagem, soltar.
class ThumbnailTexture : public QSGTexture
{
public:
    ~ThumbnailTexture() override;

    // Na sincronia do scene graph (updatePaintNode); os pixels sobem no próximo desenho.
    void setImage(const QImage &image);

    qint64 comparisonKey() const override;
    QRhiTexture *rhiTexture() const override { return m_texture; }
    // Já o tamanho da imagem nova, antes de ela subir: o nó monta a geometria com ele.
    QSize textureSize() const override { return m_size; }
    bool hasAlphaChannel() const override { return m_hasAlpha; }
    bool hasMipmaps() const override { return false; }
    void commitTextureOperations(QRhi *rhi, QRhiResourceUpdateBatch *resourceUpdates) override;

private:
    QImage m_pending;
    QRhiTexture *m_texture = nullptr;
    QSize m_size;
    bool m_hasAlpha = false;
};

} // namespace fourclip
