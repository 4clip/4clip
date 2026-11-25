#pragma once

#include <obs.hpp>

#include <vector>

namespace fourclip {

// Fontes que seguram algo exclusivo do sistema e precisam ser soltas de fato antes de outra
// abrir o mesmo recurso. A libobs destrói fontes numa thread própria (obs_source_destroy_defer):
// - um listener de stream novo na mesma porta falharia enquanto o antigo a segura;
// - uma câmera nova começando (AVCaptureSession startRunning) enquanto a antiga ainda para
//   (stopRunning) derruba o app dentro do CoreMediaIO, como ao encerrar o tour.
namespace ObsSourceRelease {

// Quanto `waitUntilReleased` espera outra parte do motor soltar a última referência. A libobs
// solta uma fonte em poucos milissegundos (o listener do SRT confere a cada 100 ms se deve parar);
// passado disso, segue com um aviso no log. O stream novo tenta abrir a porta de novo sozinho;
// a câmera não: se a antiga ainda estiver presa, a nova abre com ela parando, que é o risco do
// crash no CoreMediaIO, e o aviso no log é o que sobra para achar a causa.
constexpr int ReleaseTimeoutMs = 1500;

// Das fontes prestes a sair (input refeito ou removido, projeto trocado, prévia trocada), as que
// seguram porta ou câmera (`holdsExclusiveResource`), para `waitUntilReleased`.
std::vector<OBSWeakSourceAutoRelease> watch(const std::vector<obs_source_t *> &sources);

// Espera a libobs destruir as fontes vigiadas. Quem chama já soltou as próprias referências.
// Duas etapas: até ReleaseTimeoutMs para outra parte soltar a última referência (se não soltar,
// aviso no log); depois a destruição em si (fechar a porta, `stopRunning` da câmera), sem limite:
// dura o que o aparelho levar, porque abrir a câmera nova antes disso derruba o app. Destruição
// que passa de ReleaseTimeoutMs também vai para o log.
void waitUntilReleased(const std::vector<OBSWeakSourceAutoRelease> &watched);

// A decisão do `watch` pelo id sem versão do tipo (obs_source_get_unversioned_id) e pela sonda
// de sinal: stream (tem `ObsSignalProbe`) ou câmera (`ObsCameraTypes::isCameraType`). Outro
// recurso exclusivo entra aqui.
bool holdsExclusiveResource(const char *unversionedId, bool hasSignalProbe);

} // namespace ObsSourceRelease
} // namespace fourclip
