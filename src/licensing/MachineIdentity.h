#pragma once

#include <QString>

namespace airo {

// Este computador para o servidor de licenças. Só sai o hash do identificador do sistema
// (não dá para voltar ao identificador), o nome que o operador vê e a versão do Airo.
struct MachineIdentity
{
    QString fingerprint; // SHA-256 em hexadecimal
    QString name;
    QString appVersion;

    static MachineIdentity current();
    static QString fingerprintOf(const QByteArray &systemId);
};

} // namespace airo
