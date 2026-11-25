#pragma once

#include "ApiFunctions.h"

#include <QList>
#include <QString>

namespace fourclip {

// O que a ação faz com o que está no ar. Decide se o assistente executa direto ou pede
// confirmação ao operador (docs/ASSISTENTE.md › Cadastro de ações).
enum class ActionRisk {
    Read,     // só lê
    Prepare,  // prepara sem mudar o que está no ar (preview, fila do hinário)
    Navigate, // anda no que já está no ar (estrofe, próximo item), como as setas do teclado
    OnAir,    // muda o que está no ar ou liga uma saída: cartão de confirmação
    Stop,     // para gravação ou transmissão: confirmação em vermelho, sempre
};

inline bool needsConfirmation(ActionRisk risk)
{
    return risk == ActionRisk::OnAir || risk == ActionRisk::Stop;
}

// Um parâmetro de uma ação, como a IA o vê. Na execução vira texto (ApiParams).
struct ActionParam
{
    enum class Type { Text, Integer };

    QString name;
    Type type = Type::Text;
    QString description; // para a IA
    bool required = false;
};

// Uma ação que o assistente pode pedir: uma ferramenta para a IA que executa uma função da API.
// A validação e a regra continuam na função (ApiFunctions); aqui só ficam o formato dos
// parâmetros e o nível de risco.
struct AssistantAction
{
    QString tool;        // nome da ferramenta para a IA
    QString function;    // função da API que executa
    QString label;       // nome curto para o operador, nos cartões (traduzido)
    QString description; // para a IA
    ActionRisk risk = ActionRisk::Read;
    QList<ActionParam> params;
    ApiParams fixed = {}; // parâmetros fixos (PluginAction: action=biblia.open)
};

} // namespace fourclip
