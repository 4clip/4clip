#pragma once

#include "InputId.h"

#include <QObject>
#include <QPointer>
#include <QtQml/qqmlregistration.h>

namespace fourclip {

class Engine;
class InputModel;

// Comandos do input Navegador que não mudam a configuração: recarregar a página (botão das
// propriedades e função BrowserReload da API). Valida o id vindo do QML ou da rede.
class BrowserController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("Criado pelo App")

public:
    BrowserController(Engine *engine, const InputModel *inputs, QObject *parent = nullptr);

    // Recarrega a página do input (sem cache), no ar ou não. false: o id não é de um input
    // Navegador, e nada acontece.
    Q_INVOKABLE bool reload(int inputId);

private:
    QPointer<Engine> m_engine;
    const InputModel *m_inputs = nullptr;
};

} // namespace fourclip
