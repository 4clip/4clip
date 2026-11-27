#pragma once

#include "AudioMixes.h"
#include "AudioSettings.h"
#include "Input.h"
#include "OutputSettings.h"
#include "Playlist.h"
#include "PresetParts.h"
#include "RecordingSettings.h"
#include "Rundown.h"
#include "Shortcut.h"
#include "StreamSettings.h"
#include "TransitionButtons.h"
#include "VideoColor.h"
#include "VideoProcessing.h"
#include "WorkspaceLayout.h"

#include <QColor>
#include <QList>
#include <QString>

#include <array>

namespace fourclip {

inline constexpr int OverlayChannelCount = 4;
static_assert(RundownOverlayChannels == OverlayChannelCount, "itens da Programação ligam os mesmos canais");

struct VideoFormat
{
    // Construtores em vez de agregado: os muitos {largura, altura, fps} do código continuam
    // valendo sem a cor (e sem aviso de campo faltando).
    constexpr VideoFormat() = default;
    constexpr VideoFormat(int w, int h, double rate, VideoColor c = {})
        : width(w)
        , height(h)
        , fps(rate)
        , color(c)
    {
    }

    int width = 1920;
    int height = 1080;
    double fps = 30.0;
    // Espaço e faixa de cor do program (Rec. 709 limitada por padrão).
    VideoColor color;

    // "1080p30", "720p60", "1080p29.97"
    QString label() const { return QStringLiteral("%1p%2").arg(height).arg(fps); }
};

// Aba de inputs (como as abas do vMix).
struct Group
{
    QString key;
    QString label;
    QColor color;
};

struct AudioChannel
{
    QString name;
    double volumeDb = 0.0;
    bool muted = false;
    // Para onde o canal vai: Master e buses A–E (AudioMixes). Só o Master por padrão.
    AudioMixes::Mask mixes = AudioMixes::MasterOnly;
    // Dispositivo de entrada (id do sistema, ou "default" para o padrão). Vazio: canal sem fonte.
    QString device;
    // O Master não tem fonte própria: o volume e o mudo dele valem para todos os canais.
    bool master = false;
};

// Tudo o que um preset (.4clip) guarda. Lido e gravado pelo ProjectSerializer.
struct Project
{
    QString name;
    QString description;
    VideoFormat format;
    VideoProcessing processing; // redimensionamento e decodificação por hardware
    QList<Group> groups;
    bool smartTabs = false; // abas automáticas por tipo de input, depois das abas do operador
    QList<Input> inputs;
    QList<AudioChannel> audioChannels;
    AudioSettings audio; // Configurações › Áudio (monitoramento, sincronia, mono, referência)
    StreamSettings streaming; // sem as chaves: elas ficam no cofre do sistema
    RecordingSettings recording;
    Rundown rundown;
    Playlist playlist; // Playlist do rodapé: inputs que vão ao ar sozinhos, cada um pelo seu tempo
    WorkspaceLayout layout; // divisões da janela principal
    OutputSettings outputs; // saídas externas (telão, NDI...) e multiview
    QList<Shortcut> shortcuts; // atalhos "só neste preset" (os gerais ficam neste computador)
    TransitionButtons transitions = TransitionButtonList::defaults(); // botões do painel de transições
    // Quais partes opcionais (transmissão, atalhos, saídas e multiview) o .4clip guarda. As de
    // fora não são gravadas e, ao abrir, ficam com o padrão.
    PresetParts parts;

    InputId program = NoInput;
    InputId preview = NoInput;
    std::array<InputId, OverlayChannelCount> overlays{NoInput, NoInput, NoInput, NoInput};
};

} // namespace fourclip
