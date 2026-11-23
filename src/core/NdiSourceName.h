#pragma once

#include <QString>

namespace take {

// Partes do nome de uma fonte NDI na rede, "MÁQUINA (fonte)" (o NDI junta o nome do computador
// ao nome que o sender escolheu). Domínio puro: a lista de fontes vem do motor.
namespace NdiSourceName {

// "PULPITO-CAM (Câmera 1)" -> "PULPITO-CAM". Sem parênteses, o nome inteiro.
QString machine(const QString &name);
// "PULPITO-CAM (Câmera 1)" -> "Câmera 1". Sem parênteses, vazio.
QString source(const QString &name);

// A fonte é uma saída NDI de um Take neste computador: "<localMachine> (Take N)", com o nome do
// computador recebido de quem chama (NdiMachineName, no App: o core não lê o sistema). A máquina é
// comparada sem diferenciar maiúsculas e sem o domínio (o NDI do macOS anuncia "ESTUDIO.LOCAL").
bool isTakeOutput(const QString &name, const QString &localMachine);

} // namespace NdiSourceName
} // namespace take
