#pragma once

#include <QtGlobal>

// Combinado fixo entre o Airo e o SDK sobre o canal local de um plugin em processo separado.
//
// 1. O Airo abre um QLocalServer só para o plugin e inicia o processo.
// 2. O Airo escreve na entrada padrão do processo duas linhas: o nome do servidor e o token
//    (TokenBytes bytes aleatórios em hexadecimal). Depois fecha a entrada padrão.
// 3. O plugin conecta, manda o token numa linha e só então entrega o socket ao Qt Remote Objects.
// 4. O Airo confere o token (tempo limite HandshakeTimeoutMs) e só então entrega o socket ao QtRO.
// 5. Opcional: o plugin que registra um controlador (QML do pacote) abre uma segunda conexão no
//    mesmo servidor, com a linha "<token> controllers". Nela o plugin é a fonte (QRemoteObjectHost)
//    e o Airo a réplica dinâmica: propriedades, sinais e métodos do controlador chegam ao QML.
namespace airo::plugin::bridge {

inline constexpr int TokenBytes = 32;
inline constexpr qint64 MaxTokenLineBytes = 128;
inline constexpr int HandshakeTimeoutMs = 5000;

// Sufixo da linha do token na conexão dos controladores ("<token> controllers").
inline constexpr char ControllersRole[] = "controllers";
// Nome com que o SDK publica o controlador do plugin (um por plugin).
inline constexpr char ControllerSourceName[] = "controller";
// Variável de ambiente com a porta que o Airo reservou para o servidor local do plugin
// (permissão "localServer"). Só a porta: nada secreto vai por ambiente.
inline constexpr char LocalServerPortVariable[] = "AIRO_PLUGIN_PORT";

} // namespace airo::plugin::bridge
