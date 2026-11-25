#pragma once

#include "InputKind.h"

namespace fourclip {

struct Input;

// Padrões de áudio dos inputs novos (Configurações › Áudio › Master e padrões). Fica no preset,
// dentro das configurações de áudio, e só vale na hora de criar o input: mudar o padrão não mexe
// nos inputs que já existem, e a cópia de um input mantém o som do original.
struct NewInputAudio
{
    // Som só no ar. Hoje todo input já segue o vídeo; o oposto ("Sempre ligado") precisa do motor
    // (fase 2 do desenho), então este padrão é só guardado por enquanto.
    bool followVideo = true;
    // Câmeras e NDI nascem mudos: o som costuma vir da mesa, não da câmera.
    bool muteCameras = false;

    bool operator==(const NewInputAudio &) const = default;

    // Aplica os padrões a um input recém-montado (ainda sem id).
    void applyTo(Input &input) const;

private:
    // Quem o "Mutar microfone das câmeras novas" alcança: Câmera e NDI. Stream fica de fora:
    // costuma ser um evento remoto com som próprio.
    static bool isCameraFeed(InputKind::Value kind);
};

} // namespace fourclip
