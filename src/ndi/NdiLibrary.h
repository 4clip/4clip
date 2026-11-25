#pragma once

#include "NdiAbi.h"
#include "RuntimeState.h"

#include <QLibrary>
#include <QString>
#include <QStringList>

namespace fourclip {

// Uma candidata a runtime do NDI: abre a biblioteca por caminho (QLibrary, sem linkar no build)
// e resolve a tabela de funções. Não chama nada do NDI; quem inicia é o NdiRuntime.
//
// Uma biblioteca que abriu nunca é descarregada (o NDI cria threads próprias que podem viver
// até o fim do processo); só a que falhou na resolução é solta, em unloadRejected().
class NdiLibrary
{
public:
    explicit NdiLibrary(const QString &path);

    // Missing: o arquivo não existe. Incomplete: existe mas não abre ou falta símbolo
    // obrigatório (missingSymbols diz quais). Ready: abriu e tem tudo o que é obrigatório.
    RuntimeState load();
    void unloadRejected();

    const ndi::NdiApi &api() const { return m_api; }
    QString path() const { return m_library.fileName(); }
    QString errorString() const { return m_library.errorString(); }
    QStringList missingSymbols() const { return m_missing; }
    // Texto do NDIlib_version ("NDI SDK APPLE ... 6.4.0.2"); vazio antes de abrir.
    QString version() const;

private:
    void resolveAll();

    QLibrary m_library;
    ndi::NdiApi m_api;
    QStringList m_missing;
};

} // namespace fourclip
