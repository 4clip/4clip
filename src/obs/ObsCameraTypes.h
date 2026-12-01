#pragma once

#include <QSize>
#include <QString>
#include <QStringList>

#include "ObsPlatformNames.h"

#include <obs.h>

namespace fourclip {

// Os tipos de câmera da libobs, num lugar só: a fábrica escolhe por aqui o tipo que cria
// (ObsSourceFactory) e o ObsSourceRelease reconhece por aqui as câmeras que precisa esperar
// parar. Os nomes de cada sistema ficam em ObsPlatformNames.h; tst_obssourcerelease confere que
// todo tipo da fábrica registrado na libobs é reconhecido.
namespace ObsCameraTypes {

// Ids com versão, na ordem de preferência da fábrica.
inline constexpr auto Preferred = ObsPlatformNames::CameraTypes;

// Ids sem versão (obs_source_get_unversioned_id) de toda câmera do plugin, inclusive as que a
// fábrica não cria.
inline constexpr auto Unversioned = ObsPlatformNames::CameraUnversionedTypes;

// O id sem versão é de uma câmera? nullptr não é.
bool isCameraType(const char *unversionedId);

// Nome do preset de sessão do AVFoundation para um tamanho ("AVCaptureSessionPreset1920x1080"):
// a configuração "preset" das câmeras do macOS e o que MacDevices.cpp pergunta ao aparelho.
QString sessionPreset(QSize size);

// Grava em `settings` da câmera a resolução que vai ao plugin: `wanted` (id de CameraResolution)
// se o aparelho a aceita (`supported`), no formato do sistema (ObsPlatform); senão a automática
// do sistema (ObsPlatform::automaticCameraResolution), porque o plugin recusaria o preset e a
// câmera ficaria preta. Devolve false quando a pedida não foi aceita e caiu na automática.
bool applyResolution(obs_data_t *settings, const QString &wanted, const QStringList &supported);

} // namespace ObsCameraTypes
} // namespace fourclip
