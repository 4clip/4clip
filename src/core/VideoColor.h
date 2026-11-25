#pragma once

#include <QString>
#include <QVariantMap>

#include <optional>

namespace fourclip {

// Espaço e faixa de cor do program (Configurações › Vídeo e saída). Vão no formato do preset
// porque mudam o vídeo inteiro da libobs (obs_reset_video), como a resolução: a mesma trava e a
// mesma confirmação do motor.
struct VideoColor
{
    // Valores novos no fim; o preset grava o nome, não o número.
    enum class Space {
        Rec709, // padrão HD: câmeras, YouTube, TVs
        Rec601, // vídeo antigo SD
    };

    enum class Range {
        Limited, // 16–235: TV e YouTube
        Full,    // 0–255: arquivos para edição no computador (só gravação e transmissão)
    };

    Space space = Space::Rec709;
    Range range = Range::Limited;

    bool operator==(const VideoColor &) const = default;

    // Chaves: colorSpace ("rec709", "rec601") e colorRange ("limited", "full").
    QVariantMap toMap() const;
    // Chave ausente, de outro tipo ou nome desconhecido fica com o padrão.
    static VideoColor fromMap(const QVariantMap &map);

    static QString spaceName(Space space);
    static std::optional<Space> spaceFromName(const QString &name);
    static QString rangeName(Range range);
    static std::optional<Range> rangeFromName(const QString &name);
};

} // namespace fourclip
