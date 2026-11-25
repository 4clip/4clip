#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

// Sinal de um input que recebe pela rede (Stream). Exposto ao QML como `InputSignal.Live`...
// Estado de execução, medido pelo motor: nunca vai para o preset.
namespace fourclip {
namespace InputSignal {
Q_NAMESPACE
QML_ELEMENT

enum Value {
    None,       // o input não recebe pela rede
    Connecting, // ainda não chegou nada (conectando, ou esperando quem envia no modo listener)
    Live,       // quadros chegando
    Lost,       // chegavam e pararam (o motor tenta reconectar se o input pede)
    // A porta em que o input escuta (SRT listener, udp://@, rist://@) está em uso por outro
    // programa: nada pode chegar. O motor tenta abrir de novo sozinho e volta a Connecting.
    PortInUse,
    // O endereço de "Escutar em" (SRT listener numa interface só) não está em nenhuma rede deste
    // computador (preset de outra máquina, Wi-Fi que trocou de IP): nada pode chegar. O motor
    // confere de novo sozinho e volta a Connecting quando a rede aparece.
    AddressMissing,
};
Q_ENUM_NS(Value)

// "connecting", "live", "lost" ou "failed" (API e webhooks); vazio para None. As falhas
// dividem a chave "failed" e se distinguem pelo motivo (reason).
QString key(Value signal);
// Motivo de uma falha ("port_in_use", "address_missing"); vazio quando o estado não é falha.
QString reason(Value signal);

} // namespace InputSignal
} // namespace fourclip
