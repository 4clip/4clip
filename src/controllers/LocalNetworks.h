#pragma once

#include <QHostAddress>
#include <QList>
#include <QString>
#include <QVariantList>

namespace fourclip {

// As redes deste computador para o input Stream que escuta: os endereços para quem envia e as
// opções de "Escutar em". As funções puras recebem os candidatos (testáveis); `current` lê o
// sistema. "Endereço deste computador" tem um só critério (isOwnHost), o mesmo que o motor
// confere ao abrir a porta (ListenerPortProbe::check): a lista e o selo de sinal não discordam.
namespace LocalNetworks {

// Um endereço de uma interface do sistema.
struct Candidate
{
    QString interfaceName; // o nome que o operador reconhece (Wi-Fi, Ethernet)
    QHostAddress address;
    bool usable = true; // ligada, rodando, sem loopback nem ponto a ponto (VPN)
};

// Todos os endereços das interfaces deste computador.
QList<Candidate> current();

// [{name, address}] para quem envia, na rede local: só IPv4 de interfaces usáveis, sem
// link-local (169.254, sem DHCP); redes privadas (192.168, 10, 172.16–31) antes das outras, na
// ordem em que vieram.
QVariantList rank(const QList<Candidate> &candidates);
// O endereço salvo em "Escutar em" está neste computador: de qualquer interface (também
// loopback e VPN, que não entram em rank) ou um nome (estudio.local), que só o libsrt resolve.
bool isOwnHost(const QList<Candidate> &candidates, const QString &host);
// [{address, name, present}]: primeiro "todas as interfaces" (address vazio), depois as redes
// de rank e, se o endereço salvo `listenHost` não está entre elas, ele no fim (name vazio) com
// present = isOwnHost: um preset de outro computador aparece marcado para o operador trocar.
QVariantList listenChoices(const QList<Candidate> &candidates, const QString &listenHost);
// Para quem envia: todas as redes de rank (listenHost vazio), só a escolhida (também loopback,
// VPN ou nome, se isOwnHost), ou nenhuma se ela não é deste computador agora.
QVariantList forListenHost(const QList<Candidate> &candidates, const QString &listenHost);

} // namespace LocalNetworks
} // namespace fourclip
