#include "ActionCatalog.h"

#include "Project.h"

#include <QJsonValue>

#include <algorithm>
#include <cmath>
#include <iterator>

namespace fourclip {

namespace {

using Type = ActionParam::Type;

const QString InputKey = QStringLiteral("input");

ActionParam inputParam(bool required)
{
    return {InputKey, Type::Text,
            QStringLiteral("Input da grade: a posição (\"2\"), o nome exato (\"Câmera Geral\") ou o id "
                           "(\"id:12\"), como no estado. Prefira o nome."),
            required};
}

ActionParam hymnInputParam()
{
    return {InputKey, Type::Text, QStringLiteral("Input Hinário, se houver mais de um. Sem ele: a apresentação principal."),
            false};
}

AssistantAction action(const QString &function, const QString &label, ActionRisk risk, const QString &description,
                       QList<ActionParam> params = {})
{
    return {function, function, label, description, risk, std::move(params)};
}

AssistantAction bibleAction(const QString &tool, const QString &pluginAction, const QString &label, ActionRisk risk,
                            const QString &description, QList<ActionParam> params = {})
{
    return {tool,  QStringLiteral("PluginAction"), label, description, risk, std::move(params),
            {{QStringLiteral("action"), pluginAction}}};
}

QJsonObject schemaOf(const QList<ActionParam> &params)
{
    QJsonObject properties;
    QJsonArray required;
    for (const ActionParam &param : params) {
        const QString type = param.type == Type::Integer ? QStringLiteral("integer") : QStringLiteral("string");
        properties.insert(param.name, QJsonObject{{QStringLiteral("type"), type},
                                                  {QStringLiteral("description"), param.description}});
        if (param.required)
            required.append(param.name);
    }
    return {{QStringLiteral("type"), QStringLiteral("object")},
            {QStringLiteral("properties"), properties},
            {QStringLiteral("required"), required},
            {QStringLiteral("additionalProperties"), false}};
}

QJsonObject toolOf(const QString &name, const QString &description, const QJsonObject &schema)
{
    return {{QStringLiteral("name"), name},
            {QStringLiteral("description"), description},
            {QStringLiteral("input_schema"), schema},
            {QStringLiteral("strict"), true}};
}

// O valor de um parâmetro em texto, como a API recebe; vazio se o tipo não confere.
QString textOf(const ActionParam &param, const QJsonValue &value)
{
    if (param.type == Type::Integer) {
        const double number = value.toDouble(std::nan(""));
        if (!value.isDouble() || std::floor(number) != number)
            return {};
        return QString::number(qint64(number));
    }
    return value.isString() ? value.toString().trimmed() : QString();
}

} // namespace

ActionCatalog::ActionCatalog()
    : m_actions(firstVersion())
{
}

ActionCatalog::ActionCatalog(QList<AssistantAction> actions)
    : m_actions(std::move(actions))
{
}

const AssistantAction *ActionCatalog::find(const QString &tool) const
{
    const auto found = std::find_if(m_actions.cbegin(), m_actions.cend(),
                                    [&tool](const AssistantAction &each) { return each.tool == tool; });
    return found == m_actions.cend() ? nullptr : &*found;
}

ActionCatalog ActionCatalog::available(const QStringList &functionNames) const
{
    QList<AssistantAction> present;
    std::copy_if(m_actions.cbegin(), m_actions.cend(), std::back_inserter(present),
                 [&functionNames](const AssistantAction &each) { return functionNames.contains(each.function.toLower()); });
    return ActionCatalog(present);
}

QJsonArray ActionCatalog::tools() const
{
    QJsonArray tools;
    for (const AssistantAction &each : m_actions)
        tools.append(toolOf(each.tool, each.description, schemaOf(each.params)));
    tools.append(askChoiceTool());
    return tools;
}

std::optional<ApiParams> ActionCatalog::params(const AssistantAction &action, const QJsonObject &input, QString *error)
{
    ApiParams params = action.fixed;
    for (auto key = input.constBegin(); key != input.constEnd(); ++key) {
        const auto param = std::find_if(action.params.cbegin(), action.params.cend(),
                                        [&key](const ActionParam &each) { return each.name == key.key(); });
        if (param == action.params.cend()) {
            *error = tr("Parâmetro desconhecido em %1: %2").arg(action.tool, key.key());
            return std::nullopt;
        }
        const QString text = textOf(*param, key.value());
        if (text.isEmpty()) {
            *error = tr("Valor inválido para %1 em %2.").arg(param->name, action.tool);
            return std::nullopt;
        }
        params.insert(param->name, text);
    }
    for (const ActionParam &param : action.params) {
        if (param.required && !params.contains(param.name)) {
            *error = tr("Falta o parâmetro %1 em %2.").arg(param.name, action.tool);
            return std::nullopt;
        }
    }
    return params;
}

QList<AssistantAction> ActionCatalog::firstVersion()
{
    return switcherActions() + overlayActions() + outputActions() + itemActions() + hymnalActions() + bibleActions();
}

QList<AssistantAction> ActionCatalog::switcherActions()
{
    const ActionParam duration{QStringLiteral("duration"), Type::Integer,
                               QStringLiteral("Duração em milissegundos (100 a 10000). Sem ela: 500."), false};
    const ActionParam transition{QStringLiteral("transition"), Type::Text,
                                 QStringLiteral("Nome do botão de transição, como no estado (\"Fade\", \"Stinger 1\")."),
                                 true};
    return {
        action(QStringLiteral("PreviewInput"), tr("Preview"), ActionRisk::Prepare,
               QStringLiteral("Põe o input no preview. Não muda o que está no ar. Use para preparar o próximo."),
               {inputParam(true)}),
        action(QStringLiteral("Cut"), tr("Corte"), ActionRisk::OnAir,
               QStringLiteral("Corte seco do preview para o program. Com input, ele vai ao preview antes."),
               {inputParam(false)}),
        action(QStringLiteral("Fade"), tr("Fade"), ActionRisk::OnAir,
               QStringLiteral("Leva o preview ao ar com um Fade. Com input, ele vai ao preview antes."),
               {inputParam(false), duration}),
        action(QStringLiteral("QuickPlay"), tr("Transição padrão"), ActionRisk::OnAir,
               QStringLiteral("Leva o preview ao ar com a transição padrão do input ou do app."), {inputParam(false)}),
        action(QStringLiteral("Transition"), tr("Transição"), ActionRisk::OnAir,
               QStringLiteral("Leva o preview ao ar com o botão de transição desse nome."),
               {transition, inputParam(false)}),
        action(QStringLiteral("CutDirect"), tr("Direto no ar"), ActionRisk::OnAir,
               QStringLiteral("Põe o input direto no program, sem passar pelo preview. Prefira preview e corte."),
               {inputParam(true)}),
        action(QStringLiteral("FadeToBlack"), tr("Fade to Black"), ActionRisk::OnAir,
               QStringLiteral("Liga ou desliga o Fade to Black (tela preta na saída).")),
    };
}

QList<AssistantAction> ActionCatalog::overlayActions()
{
    QList<AssistantAction> actions;
    for (int channel = 1; channel <= OverlayChannelCount; ++channel) {
        const QString name = QStringLiteral("OverlayInput%1").arg(channel);
        actions.append(action(name + QStringLiteral("In"), tr("Overlay %1").arg(channel), ActionRisk::OnAir,
                              QStringLiteral("Liga o input no overlay %1, por cima do program (lower third, letra, "
                                             "logo). Sem input: o do preview.")
                                  .arg(channel),
                              {inputParam(false)}));
        actions.append(action(name + QStringLiteral("Out"), tr("Tirar overlay %1").arg(channel), ActionRisk::OnAir,
                              QStringLiteral("Desliga o overlay %1.").arg(channel)));
    }
    actions.append(action(QStringLiteral("OverlayInputAllOff"), tr("Tirar todos os overlays"), ActionRisk::OnAir,
                          QStringLiteral("Desliga os quatro overlays.")));
    return actions;
}

QList<AssistantAction> ActionCatalog::outputActions()
{
    return {
        action(QStringLiteral("StartRecording"), tr("Começar a gravação"), ActionRisk::OnAir,
               QStringLiteral("Começa a gravar o program.")),
        action(QStringLiteral("StartStreaming"), tr("Começar a transmissão"), ActionRisk::OnAir,
               QStringLiteral("Começa a transmitir para os destinos configurados.")),
        action(QStringLiteral("StopRecording"), tr("Parar a gravação"), ActionRisk::Stop,
               QStringLiteral("Para a gravação.")),
        action(QStringLiteral("StopStreaming"), tr("Parar a transmissão"), ActionRisk::Stop,
               QStringLiteral("Para a transmissão.")),
    };
}

QList<AssistantAction> ActionCatalog::itemActions()
{
    return {
        action(QStringLiteral("NextItem"), tr("Próximo item"), ActionRisk::Navigate,
               QStringLiteral("Próximo item da Lista, próxima página dos Slides ou próxima tela do plugin no ar, como a "
                              "seta → do teclado. Sem input: o que está no ar."),
               {inputParam(false)}),
        action(QStringLiteral("PreviousItem"), tr("Item anterior"), ActionRisk::Navigate,
               QStringLiteral("Item ou página anterior, como a seta ← do teclado. Sem input: o que está no ar."),
               {inputParam(false)}),
        action(QStringLiteral("FirstItem"), tr("Reiniciar"), ActionRisk::Navigate,
               QStringLiteral("Volta ao primeiro item da Lista, à primeira página dos Slides ou à primeira tela do "
                              "plugin no ar, como a tecla Home. Sem input: o que está no ar."),
               {inputParam(false)}),
    };
}

QList<AssistantAction> ActionCatalog::hymnalActions()
{
    const ActionParam number{QStringLiteral("number"), Type::Integer, QStringLiteral("Número do hino no hinário."), true};
    const ActionParam hymnal{QStringLiteral("hymnal"), Type::Text,
                             QStringLiteral("Nome do hinário (\"Harpa Cristã\"). Sem ele: o do hino atual."), false};
    const ActionParam stanza{QStringLiteral("value"), Type::Text,
                             QStringLiteral("Número da estrofe (\"1\" = a primeira; o refrão não conta) ou \"chorus\" "
                                            "para o refrão."),
                             true};
    const ActionParam query{QStringLiteral("query"), Type::Text, QStringLiteral("Trecho do título ou número."), true};
    const ActionParam limit{QStringLiteral("limit"), Type::Integer, QStringLiteral("Máximo de resultados (até 50)."),
                            false};
    return {
        action(QStringLiteral("HymnSearch"), tr("Procurar hino"), ActionRisk::Read,
               QStringLiteral("Procura hinos no Meu Hinário deste computador pelo título ou número. Não muda nada."),
               {query, hymnal, limit}),
        action(QStringLiteral("HymnQueueAdd"), tr("Hino na fila"), ActionRisk::Prepare,
               QStringLiteral("Põe o hino no fim da fila do Hinário, sem mostrar."), {number, hymnal, hymnInputParam()}),
        action(QStringLiteral("HymnOpen"), tr("Abrir hino"), ActionRisk::OnAir,
               QStringLiteral("Abre o hino na primeira tela, com a letra visível. Se o Hinário está no ar, a letra "
                              "aparece na hora."),
               {number, hymnal, hymnInputParam()}),
        action(QStringLiteral("HymnNext"), tr("Próxima tela do hino"), ActionRisk::Navigate,
               QStringLiteral("Próxima tela do hino."), {hymnInputParam()}),
        action(QStringLiteral("HymnPrevious"), tr("Tela anterior do hino"), ActionRisk::Navigate,
               QStringLiteral("Tela anterior do hino."), {hymnInputParam()}),
        action(QStringLiteral("HymnFirst"), tr("Começo do hino"), ActionRisk::Navigate,
               QStringLiteral("Volta à primeira tela do hino."), {hymnInputParam()}),
        action(QStringLiteral("HymnStanza"), tr("Estrofe"), ActionRisk::Navigate,
               QStringLiteral("Vai para a estrofe ou para o refrão e mostra a letra."), {stanza, hymnInputParam()}),
        action(QStringLiteral("HymnShow"), tr("Mostrar a letra"), ActionRisk::OnAir,
               QStringLiteral("Mostra a letra do hino (o fundo continua)."), {hymnInputParam()}),
        action(QStringLiteral("HymnHide"), tr("Ocultar a letra"), ActionRisk::OnAir,
               QStringLiteral("Oculta a letra do hino (o fundo continua no ar)."), {hymnInputParam()}),
    };
}

QList<AssistantAction> ActionCatalog::bibleActions()
{
    const ActionParam reference{QStringLiteral("reference"), Type::Text,
                                QStringLiteral("Referência como o operador digita: \"Jo 3:16\", \"Sl 23.1-3\", \"Salmos 23\"."),
                                true};
    const ActionParam version{QStringLiteral("version"), Type::Text,
                              QStringLiteral("Sigla de uma versão baixada (\"ARA\"). Sem ela: a da leitura atual."), false};
    return {
        bibleAction(QStringLiteral("BibleQueueAdd"), QStringLiteral("biblia.queueAdd"), tr("Passagem na fila"),
                    ActionRisk::Prepare, QStringLiteral("Põe a passagem na fila da Bíblia, sem mostrar."),
                    {reference, version}),
        bibleAction(QStringLiteral("BibleOpen"), QStringLiteral("biblia.open"), tr("Abrir passagem"),
                    ActionRisk::OnAir,
                    QStringLiteral("Abre a passagem na apresentação da Bíblia. Se a Bíblia está no ar, o texto aparece "
                                   "na hora."),
                    {reference, version}),
        bibleAction(QStringLiteral("BibleNext"), QStringLiteral("biblia.next"), tr("Próximo versículo"),
                    ActionRisk::Navigate, QStringLiteral("Próxima tela da passagem.")),
        bibleAction(QStringLiteral("BiblePrevious"), QStringLiteral("biblia.previous"), tr("Versículo anterior"),
                    ActionRisk::Navigate, QStringLiteral("Tela anterior da passagem.")),
    };
}

QJsonObject ActionCatalog::askChoiceTool()
{
    const auto text = [](const QString &description) {
        return QJsonObject{{QStringLiteral("type"), QStringLiteral("string")},
                           {QStringLiteral("description"), description}};
    };
    const QJsonObject option{
        {QStringLiteral("type"), QStringLiteral("object")},
        {QStringLiteral("properties"),
         QJsonObject{{QStringLiteral("label"), text(QStringLiteral("Texto do botão."))},
                     {QStringLiteral("value"), text(QStringLiteral("Valor devolvido quando o operador escolhe."))},
                     {QStringLiteral("detail"), text(QStringLiteral("Linha menor embaixo do texto (opcional)."))}}},
        {QStringLiteral("required"), QJsonArray{QStringLiteral("label"), QStringLiteral("value")}},
        {QStringLiteral("additionalProperties"), false}};
    const QJsonObject schema{
        {QStringLiteral("type"), QStringLiteral("object")},
        {QStringLiteral("properties"),
         QJsonObject{{QStringLiteral("question"), text(QStringLiteral("A pergunta, curta."))},
                     {QStringLiteral("options"),
                      QJsonObject{{QStringLiteral("type"), QStringLiteral("array")}, {QStringLiteral("items"), option}}}}},
        {QStringLiteral("required"), QJsonArray{QStringLiteral("question"), QStringLiteral("options")}},
        {QStringLiteral("additionalProperties"), false}};
    return toolOf(AskChoiceTool,
                  QStringLiteral("Pergunta ao operador com botões (de 2 a 8 opções). Use quando o pedido for ambíguo "
                                 "(dois inputs servem) ou faltar algo sem padrão razoável. Os valores devem vir do "
                                 "estado do 4clip."),
                  schema);
}

} // namespace fourclip
