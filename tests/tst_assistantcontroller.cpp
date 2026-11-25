#include "ApiTestRig.h"
#include "AssistantController.h"
#include "AssistantMessagesModel.h"
#include "AssistantPrompt.h"
#include "FakeAiClient.h"

#include <QJsonArray>
#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using fourclip::test::ApiTestRig;
using fourclip::test::FakeAiClient;

// O assistente com um cliente de IA falso: a IA só escolhe ferramentas; quem executa são as
// funções da API, e o que vai ao ar espera o operador. Projeto de demonstração: program = 1
// (Câmera Púlpito), preview = 4 (Boas-vindas), input 2 = Câmera Geral, 3 = Câmera Coral.
class TestAssistantController : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<ApiTestRig> rig;
    std::unique_ptr<FakeAiClient> ai;
    std::unique_ptr<AssistantController> assistant;

    AssistantMessagesModel *messages() const { return assistant->messages(); }

    QVariant last(int role) const { return messages()->data(messages()->index(messages()->count() - 1), role); }
    QString lastKind() const { return last(AssistantMessagesModel::KindRole).toString(); }
    QString lastState() const { return last(AssistantMessagesModel::StateRole).toString(); }
    int lastId() const { return last(AssistantMessagesModel::MessageIdRole).toInt(); }

    // Os resultados de ferramenta que foram no último pedido.
    QList<AiToolResult> lastResults() const
    {
        const AiTurn &turn = ai->requests.constLast().turns.constLast();
        return turn.role == AiTurn::Role::ToolResults ? turn.results : QList<AiToolResult>{};
    }

    void askFor(const AiToolCall &call)
    {
        QVERIFY(assistant->send(QStringLiteral("pedido")));
        ai->reply(FakeAiClient::calls({call}));
    }

    static QJsonObject input(const QString &reference) { return {{QStringLiteral("input"), reference}}; }

private slots:
    void init()
    {
        rig = std::make_unique<ApiTestRig>();
        ai = std::make_unique<FakeAiClient>();
        assistant = std::make_unique<AssistantController>(
            AssistantController::Deps{rig->functions.get(), rig->state, rig->inputs, ai.get()});
    }

    void cleanup()
    {
        assistant.reset();
        ai.reset();
        rig.reset();
    }

    void sendAsksTheAiWithTheStateAndTheTools()
    {
        QSignalSpy busy(assistant.get(), &AssistantController::busyChanged);
        QVERIFY(assistant->send(QStringLiteral("  o que está no ar?  ")));
        QVERIFY(assistant->busy());
        QCOMPARE(ai->requests.size(), 1);
        const AiRequest &request = ai->requests.first();
        QVERIFY(!request.system.isEmpty());
        QCOMPARE(request.turns.size(), 1);
        QCOMPARE(request.turns.first().text, QStringLiteral("o que está no ar?"));
        QCOMPARE(request.turns.first().context.value(QStringLiteral("program")).toObject().value(QStringLiteral("id")).toInt(), 1);
        QStringList tools;
        for (const QJsonValue &each : request.tools)
            tools.append(each.toObject().value(QStringLiteral("name")).toString());
        QVERIFY(tools.contains(QStringLiteral("PreviewInput")));
        QVERIFY(tools.contains(QStringLiteral("ask_choice")));

        ai->reply(FakeAiClient::text(QStringLiteral("A Câmera Púlpito.")));
        QVERIFY(!assistant->busy());
        QCOMPARE(busy.size(), 2);
        QCOMPARE(messages()->count(), 2);
        QCOMPARE(lastKind(), QStringLiteral("assistant"));
        QCOMPARE(last(AssistantMessagesModel::TextRole).toString(), QStringLiteral("A Câmera Púlpito."));
    }

    void contextLeavesOutAddressesAndUrls()
    {
        QJsonObject browser{{QStringLiteral("name"), QStringLiteral("Placar")},
                            {QStringLiteral("url"), QStringLiteral("https://painel.exemplo/?token=x")}};
        const QJsonObject state{{QStringLiteral("host"), QStringLiteral("MacBook da mídia")},
                                {QStringLiteral("httpPort"), 4601},
                                {QStringLiteral("program"), QJsonObject{{QStringLiteral("id"), 1}}},
                                {QStringLiteral("inputs"), QJsonArray{browser}}};
        const QJsonObject context = AssistantPrompt::context(state);
        QVERIFY(!context.contains(QStringLiteral("host")));
        QVERIFY(!context.contains(QStringLiteral("httpPort")));
        QVERIFY(context.contains(QStringLiteral("program")));
        const QJsonObject input = context.value(QStringLiteral("inputs")).toArray().first().toObject();
        QVERIFY(!input.contains(QStringLiteral("url")));
        QCOMPARE(input.value(QStringLiteral("name")).toString(), QStringLiteral("Placar"));
    }

    void turnsKeepTheRawAnswerAndTheStateAfterTools()
    {
        QVERIFY(assistant->send(QStringLiteral("a")));
        const QJsonArray raw{QJsonObject{{QStringLiteral("type"), QStringLiteral("thinking")},
                                         {QStringLiteral("signature"), QStringLiteral("s")}}};
        ai->reply(AiReply::answer({}, {FakeAiClient::call(QStringLiteral("PreviewInput"), input(QStringLiteral("2")))}, raw));
        const QList<AiTurn> &turns = ai->requests.constLast().turns;
        QCOMPARE(turns.size(), 3);
        QCOMPARE(turns.at(1).raw, raw);
        QCOMPARE(turns.at(2).role, AiTurn::Role::ToolResults);
        QCOMPARE(turns.at(2).context.value(QStringLiteral("preview")).toObject().value(QStringLiteral("id")).toInt(), 2);
    }

    void sendIsRefusedWhenEmptyOrBusy()
    {
        QVERIFY(!assistant->send(QStringLiteral("   ")));
        QVERIFY(assistant->send(QStringLiteral("a")));
        QVERIFY(!assistant->send(QStringLiteral("b")));
        QCOMPARE(ai->requests.size(), 1);
    }

    void prepareRunsWithoutConfirmation()
    {
        askFor(FakeAiClient::call(QStringLiteral("PreviewInput"), input(QStringLiteral("Câmera Geral"))));
        QCOMPARE(rig->switcher->previewId(), 2);
        QCOMPARE(lastKind(), QStringLiteral("action"));
        QCOMPARE(lastState(), QStringLiteral("done"));
        QCOMPARE(last(AssistantMessagesModel::TextRole).toString(), QStringLiteral("Preview · Câmera Geral"));
        QCOMPARE(ai->requests.size(), 2);
        const QList<AiToolResult> results = lastResults();
        QCOMPARE(results.size(), 1);
        QCOMPARE(results.first().callId, QStringLiteral("c1"));
        QVERIFY(!results.first().error);
        QVERIFY(results.first().content.contains(QStringLiteral("\"ok\":true")));

        ai->reply(FakeAiClient::text(QStringLiteral("Câmera Geral no preview.")));
        QVERIFY(!assistant->busy());
    }

    void onAirWaitsForTheOperator()
    {
        QSignalSpy waiting(assistant.get(), &AssistantController::waitingOperatorChanged);
        askFor(FakeAiClient::call(QStringLiteral("Cut"), input(QStringLiteral("2"))));
        QCOMPARE(rig->switcher->programId(), 1);
        QVERIFY(assistant->waitingOperator());
        QCOMPARE(waiting.size(), 1);
        QCOMPARE(lastKind(), QStringLiteral("confirm"));
        QCOMPARE(lastState(), QStringLiteral("pending"));
        QCOMPARE(last(AssistantMessagesModel::TextRole).toString(), QStringLiteral("Corte · Câmera Geral"));
        QCOMPARE(ai->requests.size(), 1);
        QVERIFY(!assistant->busy());
        QVERIFY(!assistant->send(QStringLiteral("outra coisa")));

        assistant->confirm(lastId());
        QCOMPARE(rig->switcher->programId(), 2);
        QCOMPARE(lastState(), QStringLiteral("done"));
        QVERIFY(!assistant->waitingOperator());
        QCOMPARE(ai->requests.size(), 2);
        QVERIFY(!lastResults().first().error);
    }

    void confirmingAnotherCardDoesNothing()
    {
        askFor(FakeAiClient::call(QStringLiteral("Cut")));
        assistant->confirm(lastId() + 1);
        assistant->choose(lastId(), QStringLiteral("x"));
        QCOMPARE(rig->switcher->programId(), 1);
        QVERIFY(assistant->waitingOperator());
        QCOMPARE(ai->requests.size(), 1);
    }

    void cancelKeepsTheProgramAndTellsTheAi()
    {
        askFor(FakeAiClient::call(QStringLiteral("Cut")));
        assistant->cancel(lastId());
        QCOMPARE(rig->switcher->programId(), 1);
        QCOMPARE(lastState(), QStringLiteral("cancelled"));
        QCOMPARE(ai->requests.size(), 2);
        QVERIFY(lastResults().first().content.contains(QStringLiteral("cancelou")));
    }

    void stoppingAsksInRed()
    {
        askFor(FakeAiClient::call(QStringLiteral("StopStreaming")));
        QCOMPARE(lastKind(), QStringLiteral("confirm"));
        QVERIFY(last(AssistantMessagesModel::DangerRole).toBool());
        QCOMPARE(last(AssistantMessagesModel::TextRole).toString(), QStringLiteral("Parar a transmissão"));
    }

    void unknownInputFailsWithoutACard()
    {
        askFor(FakeAiClient::call(QStringLiteral("Fade"), input(QStringLiteral("99"))));
        QVERIFY(!assistant->waitingOperator());
        QCOMPARE(lastKind(), QStringLiteral("action"));
        QCOMPARE(lastState(), QStringLiteral("failed"));
        QVERIFY(last(AssistantMessagesModel::DetailRole).toString().contains(QStringLiteral("99")));
        QCOMPARE(rig->switcher->programId(), 1);
        QVERIFY(lastResults().first().error);
    }

    void invalidParamsFail()
    {
        askFor(FakeAiClient::call(QStringLiteral("PreviewInput")));
        QCOMPARE(lastState(), QStringLiteral("failed"));
        QVERIFY(lastResults().first().error);
        QCOMPARE(rig->switcher->previewId(), 4);
    }

    void unknownToolGoesBackAsAnError()
    {
        askFor(FakeAiClient::call(QStringLiteral("SetVolume"), {{QStringLiteral("value"), 0}}));
        QCOMPARE(messages()->count(), 1); // só o pedido do operador
        QVERIFY(lastResults().first().error);
    }

    void readActionsLeaveNoLineInTheChat()
    {
        askFor(FakeAiClient::call(QStringLiteral("HymnSearch"), {{QStringLiteral("query"), QStringLiteral("graça")}}));
        QCOMPARE(messages()->count(), 1);
        QCOMPARE(lastResults().size(), 1);
    }

    void choiceWaitsForTheOperator()
    {
        const QJsonArray options{
            QJsonObject{{QStringLiteral("label"), QStringLiteral("Câmera Geral")}, {QStringLiteral("value"), QStringLiteral("2")}},
            QJsonObject{{QStringLiteral("label"), QStringLiteral("Câmera Coral")}, {QStringLiteral("value"), QStringLiteral("3")}}};
        askFor(FakeAiClient::call(QStringLiteral("ask_choice"),
                                  {{QStringLiteral("question"), QStringLiteral("Qual câmera?")},
                                   {QStringLiteral("options"), options}}));
        QCOMPARE(lastKind(), QStringLiteral("choice"));
        QCOMPARE(last(AssistantMessagesModel::OptionsRole).toList().size(), 2);
        QVERIFY(assistant->waitingOperator());

        assistant->choose(lastId(), QStringLiteral("9"));
        QCOMPARE(ai->requests.size(), 1);
        assistant->choose(lastId(), QStringLiteral("3"));
        QCOMPARE(lastState(), QStringLiteral("done"));
        QCOMPARE(last(AssistantMessagesModel::ChosenRole).toString(), QStringLiteral("3"));
        QCOMPARE(ai->requests.size(), 2);
        QVERIFY(lastResults().first().content.contains(QStringLiteral("3")));
    }

    void malformedChoiceIsAnError()
    {
        const QJsonArray options{QJsonObject{{QStringLiteral("label"), QStringLiteral("Só uma")},
                                             {QStringLiteral("value"), QStringLiteral("1")}}};
        askFor(FakeAiClient::call(QStringLiteral("ask_choice"), {{QStringLiteral("question"), QStringLiteral("?")},
                                                                  {QStringLiteral("options"), options}}));
        QVERIFY(!assistant->waitingOperator());
        QVERIFY(lastResults().first().error);
    }

    void severalCallsRunInOrderAndReturnTogether()
    {
        askFor(FakeAiClient::call(QStringLiteral("PreviewInput"), input(QStringLiteral("3")), QStringLiteral("a")));
        QCOMPARE(ai->requests.size(), 2);
        ai->reply(FakeAiClient::calls({FakeAiClient::call(QStringLiteral("PreviewInput"), input(QStringLiteral("2")),
                                                          QStringLiteral("b")),
                                       FakeAiClient::call(QStringLiteral("Cut"), {}, QStringLiteral("c"))}));
        QCOMPARE(rig->switcher->previewId(), 2);
        QCOMPARE(lastKind(), QStringLiteral("confirm"));
        QCOMPARE(ai->requests.size(), 2);

        assistant->confirm(lastId());
        QCOMPARE(rig->switcher->programId(), 2);
        const QList<AiToolResult> results = lastResults();
        QCOMPARE(results.size(), 2);
        QCOMPARE(results.at(0).callId, QStringLiteral("b"));
        QCOMPARE(results.at(1).callId, QStringLiteral("c"));
    }

    void permissionsLimitTheAssistant()
    {
        assistant->setPermissions(ApiPermission::Read | ApiPermission::Inputs);
        askFor(FakeAiClient::call(QStringLiteral("StartRecording")));
        QVERIFY(!assistant->waitingOperator());
        QCOMPARE(lastState(), QStringLiteral("failed"));
        QVERIFY(lastResults().first().error);
    }

    void failureShowsANoticeAndForgetsThePendingTurn()
    {
        QVERIFY(assistant->send(QStringLiteral("a")));
        ai->reply(AiReply::failure(QStringLiteral("sem internet")));
        QCOMPARE(lastKind(), QStringLiteral("notice"));
        QVERIFY(last(AssistantMessagesModel::TextRole).toString().contains(QStringLiteral("sem internet")));
        QVERIFY(!assistant->busy());

        QVERIFY(assistant->send(QStringLiteral("b")));
        QCOMPARE(ai->requests.constLast().turns.size(), 1);
        QCOMPARE(ai->requests.constLast().turns.first().text, QStringLiteral("b"));
    }

    void failureAfterToolsGoesBackToTheLastStablePoint()
    {
        QVERIFY(assistant->send(QStringLiteral("a")));
        ai->reply(FakeAiClient::text(QStringLiteral("ok")));
        askFor(FakeAiClient::call(QStringLiteral("PreviewInput"), input(QStringLiteral("2"))));
        ai->reply(AiReply::failure(QStringLiteral("tempo esgotado")));

        QVERIFY(assistant->send(QStringLiteral("c")));
        const QList<AiTurn> &turns = ai->requests.constLast().turns;
        QCOMPARE(turns.size(), 3);
        QCOMPARE(turns.at(0).text, QStringLiteral("a"));
        QCOMPARE(turns.at(1).role, AiTurn::Role::Assistant);
        QCOMPARE(turns.at(2).text, QStringLiteral("c"));
    }

    void refusalShowsANotice()
    {
        QVERIFY(assistant->send(QStringLiteral("a")));
        ai->reply(AiReply::refusal());
        QCOMPARE(lastKind(), QStringLiteral("notice"));
        QVERIFY(!assistant->busy());
    }

    void clearIgnoresALateReply()
    {
        QVERIFY(assistant->send(QStringLiteral("a")));
        assistant->clear();
        QCOMPARE(ai->cancels, 1);
        QVERIFY(!assistant->busy());
        ai->replyLate(FakeAiClient::calls({FakeAiClient::call(QStringLiteral("Cut"))}));
        QCOMPARE(messages()->count(), 0);
        QVERIFY(!assistant->waitingOperator());
    }

    void clearDropsThePendingCard()
    {
        askFor(FakeAiClient::call(QStringLiteral("Cut")));
        assistant->clear();
        QVERIFY(!assistant->waitingOperator());
        QVERIFY(assistant->send(QStringLiteral("de novo")));
        QCOMPARE(ai->requests.constLast().turns.size(), 1);
    }

    void stopsAfterTooManyRounds()
    {
        QVERIFY(assistant->send(QStringLiteral("a")));
        for (int round = 0; round < AssistantController::MaxRoundsPerRequest; ++round)
            ai->reply(FakeAiClient::calls(
                {FakeAiClient::call(QStringLiteral("PreviewInput"), input(QStringLiteral("2")), QString::number(round))}));
        QCOMPARE(ai->requests.size(), AssistantController::MaxRoundsPerRequest);
        QVERIFY(!ai->pending());
        QVERIFY(!assistant->busy());
        QCOMPARE(lastKind(), QStringLiteral("notice"));
    }
};

QTEST_MAIN(TestAssistantController)
#include "tst_assistantcontroller.moc"
