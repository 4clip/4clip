#pragma once

#include <QObject>

namespace fourclip {

// Permissão do sistema para ouvir microfones e interfaces (macOS pede uma vez; Windows e Linux
// costumam deixar). Interface para os controladores serem testados sem o sistema.
class MicrophoneAccess : public QObject
{
    Q_OBJECT

public:
    enum class Status {
        Undetermined, // ainda não perguntou: o sistema pergunta no primeiro pedido
        Granted,
        Denied, // o operador negou: só muda nos ajustes do sistema
    };

    using QObject::QObject;

    virtual Status status() const = 0;
    // Pede ao sistema (mostra a pergunta se ainda não foi feita). A resposta chega por changed.
    virtual void request() = 0;
    // Abre os ajustes de privacidade do microfone no sistema.
    virtual void openSystemSettings() = 0;

signals:
    void changed();
};

} // namespace fourclip
