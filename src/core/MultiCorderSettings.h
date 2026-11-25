#pragma once

#include "Input.h"
#include "InputId.h"

#include <QList>
#include <QSet>
#include <QVariantMap>

namespace fourclip {

// O que o arquivo ISO de um input guarda: a imagem (com o som do program) ou, num input só de
// áudio, o som do próprio input em WAV, como o MultiCorder do vMix. Fica fora da struct para o
// Engine (IsoTarget) usar sem depender das configurações.
enum class IsoContent {
    Picture,   // MP4/MOV com a imagem limpa do input
    AudioOnly, // WAV PCM 24 bits estéreo com o som do input
};

// MultiCorder (cada input marcado gravado em arquivo próprio, sem transições nem overlays) e
// replay (os últimos segundos do program na memória). Fica no preset, junto da gravação
// (Configurações › Gravação), com as chaves no mesmo mapa "recording" do .4clip.
struct MultiCorderSettings
{
    enum class IsoQuality {
        SameAsProgram, // mesmo codec e taxa da gravação do program
        ProResProxy,   // ProRes 422 Proxy (só MOV), para editar
    };

    static constexpr int ReplayMinSeconds = 10;
    static constexpr int ReplayMaxSeconds = 120;
    static constexpr int DefaultReplaySeconds = 30;
    static constexpr int ReplayStepSeconds = 5; // passo do controle da duração na tela

    QList<InputId> isoInputs; // na ordem em que foram marcados; sem repetição
    IsoQuality isoQuality = IsoQuality::SameAsProgram;
    bool isoWithRecording = true; // REC liga e desliga o MultiCorder junto
    // Desligado por padrão: o replay mantém um encoder sempre ligado.
    bool replayEnabled = false;
    int replaySeconds = DefaultReplaySeconds;

    bool operator==(const MultiCorderSettings &) const = default;

    // O que o ISO do input grava: um Vídeo/áudio com arquivo de som é só de áudio (WAV); todo
    // o resto tem imagem.
    static IsoContent contentOf(const Input &input);
    // Ids dos inputs só de áudio (os que gravariam WAV).
    static QSet<InputId> audioOnlyIds(const QList<Input> &inputs);
    // Quantos dos `marked` têm imagem (os que pesam na GPU e no encoder de vídeo).
    static int pictureCount(const QList<InputId> &marked, const QList<Input> &inputs);

    // Tira da lista os inputs que não existem mais. Um input que passa a ser só de áudio
    // continua marcado: grava em WAV.
    void keepOnly(const QList<Input> &inputs);

    // Chaves: isoInputs ([id]), isoQuality ("program" | "proresProxy"), isoWithRecording,
    // replayEnabled, replaySeconds. Ausentes = padrões; fora da faixa = ajustados.
    void writeTo(QVariantMap &map) const;
    static MultiCorderSettings fromMap(const QVariantMap &map);
};

} // namespace fourclip
