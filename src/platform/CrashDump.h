#pragma once

#include <QString>

// Minidump quando o 4clip cai, para saber onde caiu. Só no Windows por enquanto: lá o 4clip é um
// app de janela e some sem aviso. No macOS e no Linux o próprio sistema guarda o relatório da
// queda (Console › Relatórios de falhas; coredump), e estas funções não fazem nada.
namespace fourclip::CrashDump {

// Quantos minidumps guardar (quem instala apaga os mais velhos, LogFolder::keepNewest).
inline constexpr int DumpsKept = 3;
inline constexpr auto NameFilter = "4clip-crash-*.dmp";

// Grava 4clip-crash-<data>.dmp em `folder` quando uma exceção não tratada chega ao topo
// (acesso inválido, por exemplo). O Windows continua o caminho dele depois (relatório do WER).
void install(const QString &folder);

// Grava um minidump agora (mensagem fatal: qFatal, falta de memória na libobs). Só depois de
// install(); antes, não faz nada.
void writeNow();

} // namespace fourclip::CrashDump
