#pragma once

#include <QString>

namespace airo {

// Troca este Airo pelo pacote baixado. Nunca com o Airo aberto: start() deixa um auxiliar rodando
// fora do app, que espera o processo terminar, troca e (se pedido) abre o Airo novo. Se a troca
// falhar no meio, o auxiliar devolve o Airo antigo ao lugar.
class UpdateInstaller
{
public:
    // Por que esta cópia não pode ser trocada; a tela explica e aponta o site.
    enum class Block {
        None,
        ReadOnlyLocation, // rodando do DMG, de uma pasta só de leitura ou isolada pelo macOS
        NoPermission,     // a pasta do Airo não aceita gravação por este usuário
        NotPackaged       // build de desenvolvimento, ou Linux fora do AppImage
    };
    enum class AfterInstall { Relaunch, StayClosed };

    virtual ~UpdateInstaller() = default;

    virtual Block block() const = 0;
    // false se o auxiliar nem começou (o Airo segue como está).
    virtual bool start(const QString &packagePath, AfterInstall after) = 0;
};

} // namespace airo
