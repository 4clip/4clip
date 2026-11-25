#pragma once

#include <QtGlobal>

namespace fourclip {

// Consultas de tempo da GPU do módulo gráfico da libobs, para o ObsGpuProfiler. Uma
// implementação por módulo, escolhida no CMakeLists.txt: ObsGpuQueriesGl.cpp (OpenGL,
// GL_TIME_ELAPSED; macOS) e ObsGpuQueriesNone.cpp (sem medida; Direct3D 11 no Windows por
// enquanto). Tudo na thread de vídeo da libobs, com o contexto gráfico dela.
namespace ObsGpuQueries {

// Consulta nova; 0 quando o módulo gráfico não mede tempo de GPU.
unsigned create();
void destroy(unsigned query);
void begin(unsigned query);
void end();
// Nanossegundos da consulta já terminada; 0 se ela ainda não terminou.
quint64 elapsedNs(unsigned query);

} // namespace ObsGpuQueries
} // namespace fourclip
