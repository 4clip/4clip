#pragma once

#include "ImageAdjust.h"
#include "InputAudio.h"
#include "InputId.h"
#include "InputKind.h"
#include "InputLayer.h"
#include "Placement.h"
#include "SlideLayout.h"
#include "Transition.h"
#include "Trigger.h"

#include <QString>
#include <QStringList>
#include <QVariantMap>

#include <optional>

namespace fourclip {

// Texto que o próprio 4clip desenha no quadro (estrofe, versículo, título).
struct SlideContent
{
    QString title;
    QString body;
    SlideLayout layout = SlideLayout::FullScreen; // só Título; plugins desenham o próprio texto

    bool isEmpty() const { return title.isEmpty() && body.isEmpty(); }
    bool operator==(const SlideContent &) const = default;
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
    bool minimized = false; // cartão estreito na grade (botão direito), como no vMix

    // Configuração da fonte, por tipo. Chaves conhecidas:
    //   Camera: "device" = id do dispositivo, ou "default" para a primeira câmera do sistema;
    //           "resolution" (CameraResolution).
    //   Screen: "display" = UUID do monitor; "showCursor".
    //   Image: "file", "fit" (contain | fill | corner).   Video: "file", "loop".
    //   Camera, Screen, Video e Stream: "frameFit" (FrameFits), o enquadramento no quadro.
    //   List: "items" = [{file, seconds}] (ver MediaItem), "loop", "shuffle".
    //   Slides: "file" = PDF ou apresentação (.pptx, .ppt, .key, .odp, convertida em PDF ou em
    //           imagens no cache: SlideCache); as páginas viram itens de uma sequência avançada
    //           pelo operador.
    //   Stream: "url", "srtMode", "latencyMs", "reconnect", "buffering", "secretId",
    //           "receiveAudio" (ausente = ligado) (StreamSource).
    //   Browser: "url", "width", "height", "fps", "zoom", "transparent", "css", "pageAudio",
    //            "reloadOnAir", "stopOffAir", "interact" (BrowserSource).
    // Tipos sem a configuração necessária aparecem como placeholder com o nome do input.
    QVariantMap settings;
    // Segredo da fonte (senha do SRT). Só em memória: nunca vai ao preset nem ao QML; fica no
    // SecretStore pela chave `settings.secretId` (InputSecrets).
    QString secret;

    // Abas do painel de propriedades. Mudar estes campos não recria a fonte.
    ImageAdjust image;        // Imagem: cor e chroma key
    Placement placement;      // Posição: zoom, pan, rotação, recorte
    InputAudio audio;         // Áudio: ganho, atraso, efeitos
    QList<InputLayer> layers; // Camadas: outros inputs por cima deste
    QList<Trigger> triggers;  // Gatilhos: ações ao entrar ou sair do ar

    // Transição própria ao entrar no ar por Quick Play (e pelo duplo clique), como no vMix.
    // Vazio: usa a padrão (o primeiro botão de transição).
    std::optional<TransitionSpec> transition;
};

} // namespace fourclip
