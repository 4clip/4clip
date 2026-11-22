#pragma once

#include <array>

namespace take {

// Os tipos de câmera do macOS na libobs, num lugar só: a fábrica escolhe por aqui o tipo que cria
// (ObsSourceFactory) e o ObsSourceRelease reconhece por aqui as câmeras que precisa esperar
// parar. Tipo de câmera novo entra nas duas listas abaixo; tst_obssourcerelease confere que todo
// tipo da fábrica registrado na libobs é reconhecido.
namespace ObsCameraTypes {

// Ids com versão, na ordem de preferência da fábrica (mac-avcapture novo; depois o legado).
inline constexpr std::array<const char *, 3> Preferred = {"macos-avcapture", "av_capture_input_v2",
                                                          "av_capture_input"};

// Ids sem versão (obs_source_get_unversioned_id) de toda câmera do plugin, inclusive as que a
// fábrica não cria: av_capture_input_v2 responde av_capture_input.
inline constexpr std::array<const char *, 3> Unversioned = {"macos-avcapture", "macos-avcapture-fast",
                                                            "av_capture_input"};

// O id sem versão é de uma câmera? nullptr não é.
bool isCameraType(const char *unversionedId);

} // namespace ObsCameraTypes
} // namespace take
