#pragma once

#include "ApiTargets.h"
#include "InputId.h"

#include <QCoreApplication>
#include <QHash>
#include <QJsonObject>
#include <QString>
#include <QStringList>

#include <functional>

namespace take {

// Parâmetros de uma função, com as chaves em minúsculas ("input", "transition").
using ApiParams = QHash<QString, QString>;

struct ApiResult
{
    bool ok = true;
    QString error; // texto para o operador de quem integra, em pt-BR (tr)

    static ApiResult success() { return {}; }
    static ApiResult failure(const QString &error) { return {false, error}; }
    // {ok, error?}
    QJsonObject toJson() const;
};

// Funções da API no estilo do vMix (Function=Cut&Input=2), sem rede: o WebSocket e o HTTP
// chamam execute(). Nome sem diferenciar maiúsculas. Lista e parâmetros em docs/API.md.
//
// Executa pelos mesmos controladores dos botões e atalhos (as regras ficam neles). Diferenças
// para o ShortcutRunner, de propósito: parar gravação/transmissão não pede confirmação (quem
// integra já decidiu), e Next/PreviousItem ainda não passam por ações de plugin.
// TODO(etapa 6): NextItem/PreviousItem pelas ações de plugin, como as setas do teclado.
class ApiFunctions
{
    Q_DECLARE_TR_FUNCTIONS(ApiFunctions)

public:
    explicit ApiFunctions(ApiTargets targets);

    ApiResult execute(const QString &name, const ApiParams &params);
    // Nomes conhecidos, em minúsculas.
    QStringList names() const { return m_functions.keys(); }

private:
    using Function = std::function<ApiResult(const ApiParams &)>;

    // Input do parâmetro "input": NoInput se ausente; erro se veio vazio ou não existe.
    struct InputParam
    {
        bool given = false;
        InputId id = NoInput;
        QString error;
    };

    void add(const QString &name, Function function);
    void addSwitcherFunctions();
    void addOverlayFunctions();
    void addOutputFunctions();
    void addMediaFunctions();
    void addCaptureFunctions();

    InputParam inputParam(const ApiParams &params) const;
    ApiResult requireInput(const ApiParams &params, const std::function<void(InputId)> &action);
    ApiResult transition(const ApiParams &params, const std::function<void()> &start);
    ApiResult namedTransition(const ApiParams &params);
    ApiResult toggleOverlay(int channel, const ApiParams &params);
    ApiResult overlayIn(int channel, const ApiParams &params);
    ApiResult startOutput(bool active, void (OutputController::*toggle)());
    ApiResult stopOutput(bool active, void (OutputController::*toggle)());
    ApiResult stepItem(const ApiParams &params, int delta);

    static ApiResult busy();

    ApiTargets m_targets;
    QHash<QString, Function> m_functions;
};

} // namespace take
