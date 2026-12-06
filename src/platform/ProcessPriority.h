#pragma once

// Ritmo do 4clip no sistema. No Windows 11, um app coberto ou minimizado (o PowerPoint ou o
// navegador maximizado por cima, por exemplo) entra no modo de eficiência (EcoQoS) e perde a
// resolução de 1 ms do timer: a libobs passa a dormir em degraus de 15,6 ms e o vídeo atrasa
// quadros. No macOS e no Linux estas funções não fazem nada.
namespace fourclip::ProcessPriority {

// Pede ao sistema para não economizar no 4clip: velocidade de execução e resolução do timer
// mesmo com a janela coberta. Uma vez, no início.
void keepFullSpeed();

// A thread que chama fica acima do normal. Chamada na thread de vídeo da libobs: num notebook
// de 2 núcleos, os quadros ganham da interface quando as duas disputam a CPU.
void raiseCurrentThread();

} // namespace fourclip::ProcessPriority
