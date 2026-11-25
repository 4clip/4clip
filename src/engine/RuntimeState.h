#pragma once

namespace fourclip {

// Biblioteca externa de que um recurso do motor depende (hoje: o runtime do NDI). Sem nada de
// NDI no nome para servir a outros runtimes depois. Fica fora do Engine.h para quem só carrega
// a biblioteca (src/ndi) não depender do motor inteiro; o Engine.h inclui este arquivo.
enum class RuntimeState {
    NotInThisEngine, // o motor não tem o recurso (SimulatedEngine sem NDI, motor antigo)
    Missing,         // não achou a biblioteca em nenhum lugar conhecido
    Incomplete,      // achou, mas não abre, falta função (versão antiga) ou a CPU não serve
    Ready,
};

} // namespace fourclip
