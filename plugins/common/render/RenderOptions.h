#pragma once

#include <QSize>
#include <QString>

namespace fourclip::plugincommon {

// Como desenhar uma tela: tamanho do quadro, referência opcional ("Hino 15") abaixo da letra,
// letra oculta (só o fundo) e fundo transparente (sem a cor de fundo e com o preto da imagem como
// transparência, BlackAsAlpha: para entrar por cima da câmera sem chave).
struct RenderOptions
{
    static constexpr QSize DefaultSize { 1920, 1080 };

    QSize size = DefaultSize;
    QString reference;
    bool hidden = false;
    bool transparentBackground = false;

    bool operator==(const RenderOptions &) const = default;
};

} // namespace fourclip::plugincommon
