#pragma once

#include "NdiAbi.h"
#include "RuntimeState.h"

#include <QString>
#include <QStringList>

#include <memory>

namespace fourclip {

class NdiLibrary;

// O runtime do NDI deste computador, carregado uma vez (ao criar o motor) e sem botão de
// "procurar de novo": instalar o NDI com o 4clip aberto pede reabrir. Tenta as candidatas na
// ordem dada (NdiLibraryPaths::standard() no app; os testes passam a do runtime falso); a
// primeira que existe, abre, tem os símbolos obrigatórios, aceita a CPU e inicia vence. Uma que
// falha vai para o log e a próxima é tentada. Nunca derruba o app: sem runtime, state() diz por
// quê. Chama NDIlib_destroy no fim, então precisa sair depois de tudo o que usa a `api()`.
class NdiRuntime
{
public:
    explicit NdiRuntime(const QStringList &candidates);
    ~NdiRuntime();

    NdiRuntime(const NdiRuntime &) = delete;
    NdiRuntime &operator=(const NdiRuntime &) = delete;

    RuntimeState state() const { return m_state; }
    // A tabela de funções do runtime em uso; nullptr se ele não está pronto.
    const ndi::NdiApi *api() const;
    QString libraryPath() const;
    QString version() const;

private:
    RuntimeState tryCandidate(const QString &path);
    RuntimeState start(NdiLibrary &library);

    std::unique_ptr<NdiLibrary> m_library; // só a que ficou pronta
    RuntimeState m_state = RuntimeState::Missing;
};

} // namespace fourclip
