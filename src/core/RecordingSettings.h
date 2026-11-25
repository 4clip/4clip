#pragma once

#include "AudioMixes.h"
#include "MultiCorderSettings.h"

#include "InputId.h"

#include <QDateTime>
#include <QSet>
#include <QString>
#include <QVariantMap>

namespace fourclip {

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
    // WAV do MultiCorder (input só de áudio): PCM 24 bits estéreo. A estimativa de disco usa
    // 48 kHz de referência, como o ProRes usa 1080p30: 48000 × 24 × 2 = 2304 kbps ≈ 1,04 GB/h.
    static constexpr int WavBitsPerSample = 24;
    static constexpr int WavChannels = 2;
    static constexpr int WavReferenceSampleRate = 48000;
    static constexpr int WavKbps = WavReferenceSampleRate * WavBitsPerSample * WavChannels / 1000;

    // O que muda de um arquivo para outro no mesmo padrão de nome: {preset}, {input} e
    // {contador}. Cada tipo de arquivo garante o que o distingue: o ISO ganha "_{input}" e o
    // replay "_{contador}" quando o padrão não os tem (senão todos teriam o mesmo nome).
    struct FileNaming
    {
        // IsoAudio: o WAV de um input só de áudio (mesmo nome do ISO, outra extensão).
        enum class Kind { Program, Iso, Replay, IsoAudio };

        QString preset;
        Kind kind = Kind::Program;
        QString input;   // nome do input, só no ISO ("Program" e "Replay" nos outros)
        int counter = 1; // {contador}, com 3 dígitos ("001")

        static FileNaming program(const QString &preset) { return {preset, Kind::Program, {}, 1}; }
        static FileNaming iso(const QString &preset, const QString &input) { return {preset, Kind::Iso, input, 1}; }
        static FileNaming replay(const QString &preset) { return {preset, Kind::Replay, {}, 1}; }
        static FileNaming isoAudio(const QString &preset, const QString &input)
        {
            return {preset, Kind::IsoAudio, input, 1};
        }
        bool isIso() const { return kind == Kind::Iso || kind == Kind::IsoAudio; }
    };

    QString folder; // vazio: Filmes/4clip
    Container container = Container::Mp4;
    Quality quality = Quality::High;
    // Variáveis: {preset}, {data} (2026-11-16), {hora} (18-02-35).
    QString namePattern = QStringLiteral("{preset}_{data}_{hora}");
    Split split = Split::None;
    int splitGigabytes = 4;
    int splitMinutes = 60;
    MultiCorderSettings multiCorder;
    // Mixagem gravada: Master ou bus A–E (1–5). Vale para o program, os ISOs do MultiCorder e o
    // replay. Bus desligado na hora de gravar vira o Master (AudioSettings::effectiveMix).
    int audioMix = AudioMixes::Master;
    // Envio para a nuvem deste preset: vazio = o destino escolhido neste computador; "s3" ou
    // "drive" troca o destino (as credenciais continuam as do computador); "none" não envia.
    QString cloudDestination;

    bool operator==(const RecordingSettings &) const = default;

    Codec codec() const;
    int videoKbps() const;
    // ProRes só existe em MOV: o formato efetivo segue a qualidade.
    Container effectiveContainer() const;
    QString extension() const;
    double gigabytesPerHour() const;
    // Nome do arquivo (sem pasta), com as variáveis trocadas e caracteres proibidos removidos.
    QString fileName(const QString &presetName, const QDateTime &when) const;
    QString fileName(const FileNaming &naming, const QDateTime &when) const;
    // Padrão com {preset}, {input} e {contador} já trocados e caracteres proibidos removidos;
    // {data} e {hora} ficam para o motor nomear as partes. Nunca vazio ("4clip").
    QString patternFor(const QString &presetName) const;
    QString patternFor(const FileNaming &naming) const;
    // O padrão tem {contador} (o nome livre se acha pelo contador, não por " (2)").
    bool usesCounter(FileNaming::Kind kind) const;

    // MultiCorder: codec, taxa e formato de cada arquivo ISO; GB por hora de um input com
    // imagem, de um WAV e de todos os marcados; program + ISOs. `audioOnly`: os inputs só de
    // áudio (gravam WAV, que a qualidade do ISO não muda).
    Codec isoCodec() const;
    int isoVideoKbps() const;
    QString isoExtension() const;
    // Extensão do arquivo de cada tipo (program e replay: a da gravação; ISO: a do ISO; WAV).
    QString extensionFor(FileNaming::Kind kind) const;
    double isoGigabytesPerInput() const;
    static double wavGigabytesPerHour();
    double isoGigabytesPerHour(const QSet<InputId> &audioOnly) const;
    double totalGigabytesPerHour(const QSet<InputId> &audioOnly) const;
    // Replay: memória que os segundos guardados ocupam, pela taxa da gravação do program.
    int replayMegabytes() const;

    // Chaves: folder, container ("mp4"|"mov"), quality ("high"|"economy"|"hevc"|"edit"),
    // namePattern, split ("none"|"size"|"time"), splitGigabytes, splitMinutes, audioMix (0 =
    // Master, 1–5 = buses A–E; ausente ou inválido: Master), cloudDestination
    // (só quando escolhido: presets antigos não a têm) e as de MultiCorderSettings::writeTo.
    QVariantMap toMap() const;
    static RecordingSettings fromMap(const QVariantMap &map);
};

} // namespace fourclip
