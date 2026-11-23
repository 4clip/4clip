#pragma once

#include <array>

namespace take {

// Nomes de tipos da libobs que mudam de um sistema para outro, num lugar só: o único #if de
// sistema dos nomes de fonte e de encoder. Sistema novo: um bloco a mais aqui, a implementação de
// ObsPlatform.h e a lista de plugins em cmake/Libobs.cmake.
namespace ObsPlatformNames {

#if defined(_WIN32)

// Entrada de áudio (WASAPI). device_id = QAudioDevice::id do Qt (id do endpoint).
inline constexpr const char *AudioInput = "wasapi_input_capture";
// Tela inteira (Desktop Duplication / Windows Graphics Capture, no plugin win-capture).
inline constexpr const char *ScreenCapture = "monitor_capture";
// Câmeras (DirectShow), na ordem de preferência da fábrica, e os ids sem versão de toda câmera.
inline constexpr std::array<const char *, 1> CameraTypes = {"dshow_input"};
inline constexpr std::array<const char *, 1> CameraUnversionedTypes = {"dshow_input"};
// H.264 de hardware na ordem de preferência: NVIDIA (NVENC), Intel (Quick Sync), AMD (AMF). Cada
// plugin só registra o encoder quando a placa existe.
inline constexpr std::array<const char *, 5> HardwareH264 = {"obs_nvenc_h264_tex", "jim_nvenc", "obs_qsv11_v2",
                                                            "obs_qsv11", "h264_texture_amf"};
// Pedaços do id de um encoder de hardware (a gravação prefere hardware em qualquer codec).
inline constexpr std::array<const char *, 3> HardwareMarks = {"nvenc", "qsv", "amf"};
// Fonte dos títulos desenhados pela libobs (text-freetype2).
inline constexpr const char *TextFont = "Arial";

#else

inline constexpr const char *AudioInput = "coreaudio_input_capture";
inline constexpr const char *ScreenCapture = "screen_capture";
// mac-avcapture novo; depois o legado.
inline constexpr std::array<const char *, 3> CameraTypes = {"macos-avcapture", "av_capture_input_v2",
                                                            "av_capture_input"};
// av_capture_input_v2 responde av_capture_input; macos-avcapture-fast a fábrica não cria.
inline constexpr std::array<const char *, 3> CameraUnversionedTypes = {"macos-avcapture", "macos-avcapture-fast",
                                                                       "av_capture_input"};
inline constexpr std::array<const char *, 1> HardwareH264 = {"com.apple.videotoolbox.videoencoder.ave.avc"};
inline constexpr std::array<const char *, 1> HardwareMarks = {"videotoolbox"};
inline constexpr const char *TextFont = "Helvetica Neue";

#endif

// Encoder H.264 em software (x264), presente em todo sistema.
inline constexpr const char *SoftwareH264 = "obs_x264";

} // namespace ObsPlatformNames
} // namespace take
