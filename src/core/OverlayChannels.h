#pragma once

#include "InputId.h"

#include <array>

namespace fourclip {

// Canais de overlay do switcher (OV1–OV3: lower third, logo e versículo cobrem o uso real).
inline constexpr int OverlayChannelCount = 3;
// Presets, atalhos e gatilhos antigos tinham 4 canais: o que apontava para o OV4 sai ao abrir.
inline constexpr int LegacyOverlayChannelCount = 4;

// Um input por canal; NoInput: canal vazio.
using OverlayChannels = std::array<InputId, OverlayChannelCount>;

constexpr OverlayChannels noOverlays()
{
    OverlayChannels channels{};
    channels.fill(NoInput);
    return channels;
}

// Canal de 0 a OverlayChannelCount-1 (o número na tela é channel + 1).
constexpr bool isOverlayChannel(int channel)
{
    return channel >= 0 && channel < OverlayChannelCount;
}

} // namespace fourclip
