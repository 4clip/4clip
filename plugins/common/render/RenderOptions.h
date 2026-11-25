#pragma once

#include <QSize>
#include <QString>

namespace fourclip::plugincommon {

// Como desenhar uma tela: tamanho do quadro, referência opcional ("Hino 15") abaixo da letra
// e letra oculta (só o fundo).
struct RenderOptions
{
    static constexpr QSize DefaultSize { 1920, 1080 };

    QSize size = DefaultSize;
    QString reference;
    bool hidden = false;

    bool operator==(const RenderOptions &) const = default;
};

} // namespace fourclip::plugincommon
