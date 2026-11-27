#pragma once

#include "ApiPermissions.h"
#include "ApiTargets.h"
#include "InputId.h"
#include "ItemStep.h"

#include <QCoreApplication>
#include <QHash>
#include <QJsonObject>
#include <QString>
#include <QStringList>

#include <functional>
#include <memory>
#include <optional>

namespace fourclip {

class ApiAudioFunctions;
class ApiPluginFunctions;
class ApiTransitionFunctions;

// Parâmetros de uma função, com as chaves em minúsculas ("input", "transition").
using ApiParams = QHash<QString, QString>;

struct ApiResult
{
    // Código de erro para máquinas; vazio numa falha comum (o texto explica).
    static inline const QString ForbiddenCode = QStringLiteral("forbidden");
    // A função depende de algo desligado agora (plugin desativado).
    static inline const QString NotAvailableCode = QStringLiteral("not_available");

    bool ok = true;
    QString error; // texto para o operador de quem integra, em pt-BR (tr)
    QString code;
    // Dados de uma função que responde algo (HymnSearch: {"results": [...]}): vão na resposta
    // ao lado de "ok" (no HTTP, no JSON da resposta; no WebSocket, no "result").
    QJsonObject fields = {};

    static ApiResult success() { return {}; }
    static ApiResult success(const QJsonObject &fields) { return {true, {}, {}, fields}; }
    static ApiResult failure(const QString &error) { return {false, error, {}}; }
    // O token não tem a permissão (HTTP 403; no WebSocket, code "forbidden").
    static ApiResult forbidden(const QString &error) { return {false, error, ForbiddenCode}; }
    static ApiResult notAvailable(const QString &error) { return {false, error, NotAvailableCode}; }
    bool isForbidden() const { return code == ForbiddenCode; }
    // {ok, error?, code?, ...fields}
    QJsonObject toJson() const;
};

// Funções da API no estilo do vMix (Function=Cut&Input=2), sem rede: o WebSocket e o HTTP
// chamam execute(). Nome sem diferenciar maiúsculas. Lista e parâmetros em docs/API.md.
// Cada função declara na tabela a permissão que exige (Inputs, Transmissão...); execute()
// confere com a do token antes de rodar.
//
// Executa pelos mesmos controladores dos botões e atalhos (as regras ficam neles). Diferenças
// para o ShortcutRunner, de propósito: parar gravação/transmissão não pede confirmação (quem
// integra já decidiu). NextItem/PreviousItem/FirstItem seguem a regra das setas e da tecla Home
// (ItemStep), inclusive a próxima/anterior/primeira dos inputs de plugin.
class ApiFunctions
{
    Q_DECLARE_TR_FUNCTIONS(ApiFunctions)

public:
    explicit ApiFunctions(ApiTargets targets);
    ~ApiFunctions();

    // Sem a permissão da função: forbidden, e nada roda.
    ApiResult execute(const QString &name, const ApiParams &params, ApiPermissions granted);
    // Nomes conhecidos, em minúsculas.
    QStringList names() const { return m_functions.keys(); }
    // A permissão que a função exige; nullopt se ela não existe.
    std::optional<ApiPermission> permissionOf(const QString &name) const;

private:
    using Function = std::function<ApiResult(const ApiParams &)>;

    struct Entry
    {
        ApiPermission permission;
        Function function;
    };

    // Input do parâmetro "input": NoInput se ausente; erro se veio vazio ou não existe.
    struct InputParam
    {
        bool given = false;
        InputId id = NoInput;
        QString error;
    };

    void add(const QString &name, ApiPermission permission, Function function);
    void addSwitcherFunctions();
    void addOverlayFunctions();
    void addRetiredOverlayFunctions();
    void addOutputFunctions();
    void addMediaFunctions();
    void addCaptureFunctions();
    void addAudioFunctions();
    void addTransitionFunctions();
    void addPluginFunctions();
    void addBrowserFunctions();
    ApiResult reloadBrowser(const ApiParams &params);

    InputParam inputParam(const ApiParams &params) const;
    ApiResult requireInput(const ApiParams &params, const std::function<void(InputId)> &action);
    ApiResult transition(const ApiParams &params, const std::function<void()> &start);
    ApiResult namedTransition(const ApiParams &params);
    ApiResult fade(const ApiParams &params);
    // O botão de transição com esse nome leva o preview ao ar; nome desconhecido falha.
    ApiResult runNamed(const ApiParams &params, const QString &name);
    ApiResult toggleOverlay(int channel, const ApiParams &params);
    ApiResult overlayIn(int channel, const ApiParams &params);
    ApiResult startOutput(bool active, void (OutputController::*toggle)());
    ApiResult stopOutput(bool active, void (OutputController::*toggle)());
    ApiResult moveItem(const ApiParams &params, ItemStep::Move move);

    static ApiResult busy();

    ApiTargets m_targets;
    QHash<QString, Entry> m_functions;
    std::unique_ptr<ApiAudioFunctions> m_audio; // funções de áudio (ApiTargets::audio)
    std::unique_ptr<ApiTransitionFunctions> m_transitions; // botões de transição (ApiTargets::transitions)
    std::unique_ptr<ApiPluginFunctions> m_plugins; // PluginAction e hinário (ApiTargets::plugins)
};

} // namespace fourclip
