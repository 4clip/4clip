#pragma once

#include "InputKind.h"

#include <QString>
#include <QVariantMap>

#include <optional>

namespace fourclip {

// Configurações › Vídeo e saída › Processamento: como o motor redimensiona e abre os vídeos.
// Fica no preset (o mesmo projeto se comporta igual em outro computador).
struct VideoProcessing
{
    // Filtro usado quando uma fonte tem resolução diferente do projeto (câmera 720p num
    // projeto 1080p). Valores novos no fim; o preset grava o nome, não o número.
    enum class ScaleQuality {
        Bicubic,  // padrão: nítido sem pesar
        Bilinear, // mais leve, um pouco mais suave
        Lanczos,  // mais nítido, mais trabalho para a GPU
    };

    ScaleQuality scaleQuality = ScaleQuality::Bicubic;
    // Vídeos e listas abrem pela GPU (VideoToolbox no Mac), aliviando o processador.
    bool hardwareDecoding = true;

    bool operator==(const VideoProcessing &) const = default;

    // Trocar de `previous` para este processamento exige recriar as fontes de um input do tipo
    // `kind`? Só a decodificação por hardware é lida ao criar a fonte, e só vídeos e listas
    // decodificam vídeo (as páginas dos slides são imagens). O filtro de redimensionamento muda
    // nos itens das cenas, sem recriar nada: câmeras, NDI e textos nunca caem por isso.
    bool needsNewSource(InputKind::Value kind, const VideoProcessing &previous) const;

    // Chaves: scaleQuality ("bicubic", "bilinear", "lanczos") e hardwareDecoding.
    QVariantMap toMap() const;
    // Chave ausente, de outro tipo ou nome desconhecido fica com o padrão.
    static VideoProcessing fromMap(const QVariantMap &map);

    static QString scaleQualityName(ScaleQuality quality);
    static std::optional<ScaleQuality> scaleQualityFromName(const QString &name);
};

} // namespace fourclip
