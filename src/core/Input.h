#pragma once

#include "InputKind.h"

#include <QString>
#include <QStringList>
#include <QVariantMap>

namespace take {

// Identificador estável de um input dentro do projeto. Não é a posição na grade
// (essa é o "número" mostrado ao operador e muda quando os inputs são reordenados).
using InputId = int;
inline constexpr InputId NoInput = -1;

// Texto que o próprio Take desenha no quadro (estrofe, versículo, título).
struct SlideContent
{
    QString title;
    QString body;

    bool isEmpty() const { return title.isEmpty() && body.isEmpty(); }
};

struct Input
{
    InputId id = NoInput;
    QString name;
    InputKind::Value kind = InputKind::Camera;
    QString detail;      // linha secundária na grade, ex.: "Câmera · NDI"
    SlideContent slide;
    QStringList groups;  // chaves das abas em que o input aparece
    bool muted = false;

    // Configuração da fonte, por tipo. Chaves conhecidas:
    //   Camera: "device" = id do dispositivo, ou "default" para a primeira câmera do sistema.
    //   Screen: "display" = UUID do monitor; "showCursor".
    //   Image: "file", "fit" (contain | fill | corner).   Video: "file", "loop".
    //   List: "items" = [{file, seconds}] (ver MediaItem), "loop", "shuffle".
    //   Slides: "file" = PDF; as páginas viram itens de uma sequência avançada pelo operador.
    // Tipos sem a configuração necessária aparecem como placeholder com o nome do input.
    QVariantMap settings;
};

} // namespace take
