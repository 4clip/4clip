#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

// Tipos de input. Exposto ao QML como `InputKind.Camera`, `InputKind.Image`...
// Para criar um tipo novo: acrescente aqui (no fim, para não mudar os valores
// gravados em presets), em displayName() e no diálogo de adicionar input.
namespace fourclip {
namespace InputKind {
Q_NAMESPACE
QML_ELEMENT

enum Value {
    Camera,
    Screen,
    Network, // NDI (o nome fica "Network": vai gravado nos presets)
    Video,
    Image,
    List,
    Slides,
    Title,
    Browser,
    Plugin, // tipo oferecido por um plugin: settings "plugin" e "type" dizem qual (ver PluginInput)
    Stream, // SRT, RTMP, HLS... pela rede (ver StreamSource)
};
Q_ENUM_NS(Value)

QString displayName(Value kind);

// Tipos cujo conteúdo é texto desenhado pelo 4clip (título, lower third).
bool isTextBased(Value kind);

// Tipos que podem trazer som (câmera, NDI, stream, vídeo, lista, navegador). A captura de tela
// ainda não captura o áudio do sistema.
bool hasAudio(Value kind);
// Traz quadro novo a cada tique, vindo de fora (câmera, stream da rede): pesa no computador
// mesmo fora do ar (Impacto no computador).
bool bringsLiveFrames(Value kind);
// Recebe pela rede (Stream e NDI): o motor mede o sinal (conectando, no ar, perdido), há
// "Reconectar" e o som da fonte é opcional (NetworkAudio). Tipo de rede novo entra aqui.
bool receivesFromNetwork(Value kind);

} // namespace InputKind
} // namespace fourclip
