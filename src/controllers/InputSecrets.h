#pragma once

#include "Input.h"

#include <QList>
#include <QString>

namespace fourclip {

class SecretStore;

// Senhas das fontes (SRT) no cofre do sistema. O preset guarda só `settings.secretId`; a senha
// fica no SecretStore ("inputs/<secretId>/passphrase") e em memória no Input::secret.
//
// Remover um input não apaga a senha: o preset salvo em disco ainda pode trazer o input de volta.
class InputSecrets
{
public:
    explicit InputSecrets(SecretStore *store);

    // A senha do input mudou (o operador digitou ou apagou): dá um secretId novo a quem tem
    // senha e ainda não tem chave, e grava (ou apaga, se ficou vazia). Só para senha mudada:
    // uma senha que não foi lida do cofre (Keychain negado) chega vazia e não pode apagar a
    // guardada. Vazio se deu certo; senão, o motivo.
    QString save(Input &input) const;
    // "Salvar como": cada input com senha ganha uma chave nova com a mesma senha, para o preset
    // novo e o antigo não dividirem a senha (trocar num não troca no outro). Devolve os inputs
    // que mudaram de chave.
    QList<Input> fork(const QList<Input> &inputs) const;
    // Ao abrir um preset: lê a senha de cada input que tem chave.
    void fill(QList<Input> &inputs) const;

    static QString keyFor(const QString &secretId);

private:
    SecretStore *m_store = nullptr;
};

} // namespace fourclip
