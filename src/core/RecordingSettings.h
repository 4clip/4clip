#pragma once

#include <QDateTime>
#include <QString>
#include <QVariantMap>

namespace take {

// Gravação do program (Configurações › Gravação). Fica no preset.
struct RecordingSettings
{
    enum class Container { Mp4, Mov };
    enum class Quality {
        High,    // H.264 · 12 Mbps (recomendado)
        Economy, // H.264 · 6 Mbps
        Hevc,    // HEVC · 8 Mbps (alta eficiência)
        Edit,    // ProRes 422 Proxy · ~45 Mbps (só MOV)
    };
    enum class Codec { H264, Hevc, ProRes };
    enum class Split { None, BySize, ByTime };

    static constexpr int AudioKbps = 160;

    QString folder; // vazio: Filmes/Take
    Container container = Container::Mp4;
    Quality quality = Quality::High;
    // Variáveis: {preset}, {data} (2026-11-16), {hora} (18-02-35).
    QString namePattern = QStringLiteral("{preset}_{data}_{hora}");
    Split split = Split::None;
    int splitGigabytes = 4;
    int splitMinutes = 60;

    bool operator==(const RecordingSettings &) const = default;

    Codec codec() const;
    int videoKbps() const;
    // ProRes só existe em MOV: o formato efetivo segue a qualidade.
    Container effectiveContainer() const;
    QString extension() const;
    double gigabytesPerHour() const;
    // Nome do arquivo (sem pasta), com as variáveis trocadas e caracteres proibidos removidos.
    QString fileName(const QString &presetName, const QDateTime &when) const;
    // Padrão com {preset} já trocado e caracteres proibidos removidos; {data} e {hora} ficam
    // para o motor nomear as partes. Nunca vazio ("Take").
    QString patternFor(const QString &presetName) const;

    // Chaves: folder, container ("mp4"|"mov"), quality ("high"|"economy"|"hevc"|"edit"),
    // namePattern, split ("none"|"size"|"time"), splitGigabytes, splitMinutes.
    QVariantMap toMap() const;
    static RecordingSettings fromMap(const QVariantMap &map);
};

} // namespace take
