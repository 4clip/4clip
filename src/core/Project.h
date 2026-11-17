#pragma once

#include "Input.h"

#include <QColor>
#include <QList>
#include <QString>

#include <array>

namespace take {

inline constexpr int OverlayChannelCount = 4;

struct VideoFormat
{
    int width = 1920;
    int height = 1080;
    double fps = 30.0;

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
    bool busA = true;
    bool busB = false;
    // Dispositivo de entrada (id do sistema, ou "default" para o padrão). Vazio: canal sem fonte.
    QString device;
    // O Master não tem fonte própria: o volume e o mudo dele valem para todos os canais.
    bool master = false;
};

// Tudo o que um preset (.take) guarda. Hoje vem do projeto de exemplo;
// na etapa 4 vem de um arquivo, lido por um ProjectSerializer.
struct Project
{
    QString name;
    VideoFormat format;
    QList<Group> groups;
    QList<Input> inputs;
    QList<AudioChannel> audioChannels;

    InputId program = NoInput;
    InputId preview = NoInput;
    std::array<InputId, OverlayChannelCount> overlays{NoInput, NoInput, NoInput, NoInput};
};

} // namespace take
