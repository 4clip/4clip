#pragma once

#include "Input.h"
#include "InputId.h"

#include <QList>
#include <QVariantMap>

namespace take {

// MultiCorder (cada input marcado gravado em arquivo próprio, sem transições nem overlays) e
// replay (os últimos segundos do program na memória). Fica no preset, junto da gravação
// (Configurações › Gravação), com as chaves no mesmo mapa "recording" do .take.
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

    // Inputs que o MultiCorder grava: os que têm imagem. Só áudio (um Vídeo/áudio com arquivo
    // de som) fica de fora.
    // TODO(etapa 4): gravar input só de áudio em WAV, como o vMix faz.
    static bool canRecord(const Input &input);

    // Tira da lista os inputs que não existem mais e os que deixaram de ter imagem (um
    // Vídeo/áudio que passou a tocar um arquivo de som): marca que não grava não conta nas
    // estimativas de disco.
    void keepOnly(const QList<Input> &inputs);

    // Chaves: isoInputs ([id]), isoQuality ("program" | "proresProxy"), isoWithRecording,
    // replayEnabled, replaySeconds. Ausentes = padrões; fora da faixa = ajustados.
    void writeTo(QVariantMap &map) const;
    static MultiCorderSettings fromMap(const QVariantMap &map);
};

} // namespace take
