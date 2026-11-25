#pragma once

#include "AssistantAction.h"

#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonObject>
#include <QStringList>

#include <optional>

namespace fourclip {

// As ações que o assistente pode pedir, cada uma ligada a uma função da API.
//
// A primeira versão expõe só o switcher (preview, transições, overlays, FTB), gravação e
// transmissão, itens de Lista/Slides, o Meu Hinário e a Bíblia. Áudio fica de fora de propósito
// (docs/ASSISTENTE.md › Fora da v1). Ação nova: uma linha aqui e um teste; a função da API já
// valida os parâmetros e aplica a regra.
class ActionCatalog
{
    Q_DECLARE_TR_FUNCTIONS(ActionCatalog)

public:
    // Ferramenta de conversa: a IA pergunta com opções e o operador escolhe num cartão.
    static inline const QString AskChoiceTool = QStringLiteral("ask_choice");
    static constexpr int MinChoiceOptions = 2;
    static constexpr int MaxChoiceOptions = 8;

    // As ações da primeira versão.
    ActionCatalog();
    explicit ActionCatalog(QList<AssistantAction> actions);

    const QList<AssistantAction> &actions() const { return m_actions; }
    // nullptr se não há ação com esse nome de ferramenta.
    const AssistantAction *find(const QString &tool) const;
    // Só as ações cujas funções existem neste app (nomes em minúsculas, como ApiFunctions::names):
    // sem plugins, sem as funções do hinário; sem MultiCorder, sem as dele.
    ActionCatalog available(const QStringList &functionNames) const;
    // As ferramentas para a IA (esquema estrito), com a de perguntar.
    QJsonArray tools() const;

    // A entrada que a IA mandou, convertida nos parâmetros da função, com os fixos da ação.
    // nullopt e `error` preenchido se falta parâmetro obrigatório, sobra parâmetro ou o tipo
    // não confere.
    static std::optional<ApiParams> params(const AssistantAction &action, const QJsonObject &input, QString *error);

private:
    static QList<AssistantAction> firstVersion();
    static QList<AssistantAction> switcherActions();
    static QList<AssistantAction> overlayActions();
    static QList<AssistantAction> outputActions();
    static QList<AssistantAction> itemActions();
    static QList<AssistantAction> hymnalActions();
    static QList<AssistantAction> bibleActions();
    static QJsonObject askChoiceTool();

    QList<AssistantAction> m_actions;
};

} // namespace fourclip
