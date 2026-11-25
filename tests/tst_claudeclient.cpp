#include "AssistantKey.h"
#include "AssistantSettingsController.h"
#include "ClaudeAiClient.h"
#include "ClaudeMessages.h"
#include "FakeClaudeServer.h"
#include "MemorySecretStore.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <optional>

using namespace fourclip;
using fourclip::test::FakeClaudeServer;

// O cliente da API da Claude: o formato do pedido (histórico só por acréscimo, fallback,
// cache, thinking preservado), a leitura da resposta, os erros e a chave no cofre.
class TestClaudeClient : public QObject
{
    Q_OBJECT

private:
    static constexpr int WaitMs = 5000;

    static QJsonObject state() { return {{QStringLiteral("program"), QJsonObject{{QStringLiteral("id"), 1}}}}; }

    static AiRequest request(const QList<AiTurn> &turns)
    {
        const QJsonArray tools{QJsonObject{{QStringLiteral("name"), QStringLiteral("Cut")}}};
        return {QStringLiteral("Regras"), turns, tools};
    }

    static QJsonObject json(const QByteArray &body) { return QJsonDocument::fromJson(body).object(); }

    static QJsonArray contentOf(const QJsonObject &body, int message)
    {
        return body.value(QStringLiteral("messages")).toArray().at(message).toObject().value(QStringLiteral("content")).toArray();
    }

private slots:
    void bodyAsksForAdaptiveThinkingFallbackAndCache()
    {
        const QJsonObject body = ClaudeMessages::body(request({AiTurn::user(QStringLiteral("corta"), state())}), {});
        QCOMPARE(body.value(QStringLiteral("model")).toString(), QStringLiteral("claude-opus-5-5"));
        const QJsonObject thinking = body.value(QStringLiteral("thinking")).toObject();
        QCOMPARE(thinking.value(QStringLiteral("type")).toString(), QStringLiteral("adaptive"));
        QCOMPARE(thinking.value(QStringLiteral("block_binding")).toObject().value(QStringLiteral("prefix_mismatch_behavior")).toString(),
                 QStringLiteral("drop_block"));
        QCOMPARE(body.value(QStringLiteral("fallbacks")).toString(), QStringLiteral("default"));
        QCOMPARE(body.value(QStringLiteral("output_config")).toObject().value(QStringLiteral("effort")).toString(),
                 QStringLiteral("medium"));
        QCOMPARE(body.value(QStringLiteral("cache_control")).toObject().value(QStringLiteral("type")).toString(),
                 QStringLiteral("ephemeral"));
        QVERIFY(!body.contains(QStringLiteral("tool_choice"))); // forçar ferramenta é recusado no Opus 5.5
        QCOMPARE(body.value(QStringLiteral("system")).toArray().first().toObject().value(QStringLiteral("text")).toString(),
                 QStringLiteral("Regras"));
    }

    void userTurnCarriesTheStateBeforeTheRequest()
    {
        const QJsonObject body = ClaudeMessages::body(request({AiTurn::user(QStringLiteral("corta"), state())}), {});
        const QJsonArray content = contentOf(body, 0);
        QCOMPARE(content.size(), 2);
        QVERIFY(content.at(0).toObject().value(QStringLiteral("text")).toString().contains(QStringLiteral("\"program\"")));
        QCOMPARE(content.at(1).toObject().value(QStringLiteral("text")).toString(), QStringLiteral("corta"));
    }

    void assistantAnswerIsReplayedExactly()
    {
        const QJsonArray raw{
            QJsonObject{{QStringLiteral("type"), QStringLiteral("thinking")}, {QStringLiteral("thinking"), QString()},
                        {QStringLiteral("signature"), QStringLiteral("assinatura")}},
            QJsonObject{{QStringLiteral("type"), QStringLiteral("tool_use")}, {QStringLiteral("id"), QStringLiteral("t1")},
                        {QStringLiteral("name"), QStringLiteral("Cut")}, {QStringLiteral("input"), QJsonObject{}}}};
        const AiToolCall call{QStringLiteral("t1"), QStringLiteral("Cut"), {}};
        const QJsonObject body = ClaudeMessages::body(
            request({AiTurn::user(QStringLiteral("a"), {}), AiTurn::assistant({}, {call}, raw)}), {});
        QCOMPARE(contentOf(body, 1), raw);
    }

    void assistantWithoutRawIsBuiltFromTextAndCalls()
    {
        const AiToolCall call{QStringLiteral("t1"), QStringLiteral("Cut"), {}};
        const QJsonObject body = ClaudeMessages::body(
            request({AiTurn::user(QStringLiteral("a"), {}), AiTurn::assistant(QStringLiteral("Vou cortar."), {call}, {})}), {});
        const QJsonArray content = contentOf(body, 1);
        QCOMPARE(content.size(), 2);
        QCOMPARE(content.at(1).toObject().value(QStringLiteral("type")).toString(), QStringLiteral("tool_use"));
    }

    void toolResultsCarryErrorsAndTheNewState()
    {
        const QList<AiToolResult> results{{QStringLiteral("t1"), QStringLiteral("{\"ok\":true}"), false},
                                          {QStringLiteral("t2"), QStringLiteral("Input não encontrado"), true}};
        const QJsonObject body = ClaudeMessages::body(request({AiTurn::toolResults(results, state())}), {});
        const QJsonArray content = contentOf(body, 0);
        QCOMPARE(content.size(), 3);
        QCOMPARE(content.at(0).toObject().value(QStringLiteral("tool_use_id")).toString(), QStringLiteral("t1"));
        QVERIFY(!content.at(0).toObject().contains(QStringLiteral("is_error")));
        QVERIFY(content.at(1).toObject().value(QStringLiteral("is_error")).toBool());
        QCOMPARE(content.at(2).toObject().value(QStringLiteral("type")).toString(), QStringLiteral("text"));
    }

    void replyReadsTextAndToolCallsAndKeepsTheRaw()
    {
        const QByteArray body = R"({"stop_reason":"tool_use","content":[
            {"type":"thinking","thinking":"","signature":"s"},
            {"type":"text","text":"Vou preparar."},
            {"type":"tool_use","id":"t1","name":"PreviewInput","input":{"input":"Câmera Geral"}}]})";
        const AiReply reply = ClaudeMessages::reply(200, body);
        QCOMPARE(reply.status, AiReply::Status::Ok);
        QCOMPARE(reply.text, QStringLiteral("Vou preparar."));
        QCOMPARE(reply.calls.size(), 1);
        QCOMPARE(reply.calls.first().name, QStringLiteral("PreviewInput"));
        QCOMPARE(reply.calls.first().input.value(QStringLiteral("input")).toString(), QStringLiteral("Câmera Geral"));
        QCOMPARE(reply.raw.size(), 3);
    }

    void refusalAndCutAnswersAreNotOk()
    {
        QCOMPARE(ClaudeMessages::reply(200, R"({"stop_reason":"refusal","content":[]})").status, AiReply::Status::Refused);
        QCOMPARE(ClaudeMessages::reply(200, R"({"stop_reason":"max_tokens","content":[]})").status, AiReply::Status::Failed);
        QCOMPARE(ClaudeMessages::reply(200, "não é json").status, AiReply::Status::Failed);
    }

    void httpErrorsExplainWhatToDo_data()
    {
        QTest::addColumn<int>("status");
        QTest::addColumn<QString>("expected");
        QTest::newRow("401") << 401 << QStringLiteral("chave");
        QTest::newRow("429") << 429 << QStringLiteral("limite");
        QTest::newRow("529") << 529 << QStringLiteral("sobrecarregado");
        QTest::newRow("503") << 503 << QStringLiteral("problemas");
        QTest::newRow("400") << 400 << QStringLiteral("campo errado");
    }

    void httpErrorsExplainWhatToDo()
    {
        QFETCH(int, status);
        QFETCH(QString, expected);
        const AiReply reply = ClaudeMessages::reply(status, R"({"type":"error","error":{"message":"campo errado"}})");
        QCOMPARE(reply.status, AiReply::Status::Failed);
        QVERIFY2(reply.error.contains(expected), qPrintable(reply.error));
    }

    void clientSendsTheHeadersAndDeliversTheAnswer()
    {
        FakeClaudeServer server;
        QNetworkAccessManager network;
        ClaudeAiClient client({&network, [] { return QStringLiteral("sk-ant-teste"); }, server.endpoint()});
        std::optional<AiReply> reply;
        client.send(request({AiTurn::user(QStringLiteral("oi"), {})}), [&reply](const AiReply &r) { reply = r; });
        QVERIFY(!reply);
        QTRY_VERIFY_WITH_TIMEOUT(reply.has_value(), WaitMs);
        QCOMPARE(reply->status, AiReply::Status::Ok);
        QCOMPARE(reply->text, QStringLiteral("Pronto."));
        QCOMPARE(server.requests.size(), 1);
        const FakeClaudeServer::Request &sent = server.requests.first();
        QCOMPARE(sent.headers.value("x-api-key"), QByteArray("sk-ant-teste"));
        QCOMPARE(sent.headers.value("anthropic-version"), ClaudeMessages::ApiVersion);
        QCOMPARE(sent.headers.value("anthropic-beta"), ClaudeMessages::Betas);
        QCOMPARE(json(sent.body).value(QStringLiteral("model")).toString(), QStringLiteral("claude-opus-5-5"));
    }

    void missingKeyFailsWithoutTheNetwork()
    {
        FakeClaudeServer server;
        QNetworkAccessManager network;
        ClaudeAiClient client({&network, [] { return QString(); }, server.endpoint()});
        std::optional<AiReply> reply;
        client.send(request({AiTurn::user(QStringLiteral("oi"), {})}), [&reply](const AiReply &r) { reply = r; });
        QVERIFY(!reply); // nunca dentro de send()
        QTRY_VERIFY_WITH_TIMEOUT(reply.has_value(), WaitMs);
        QCOMPARE(reply->status, AiReply::Status::Failed);
        QVERIFY(reply->error.contains(QStringLiteral("chave")));
        QVERIFY(server.requests.isEmpty());
    }

    void cancelDropsTheAnswer()
    {
        FakeClaudeServer server;
        QNetworkAccessManager network;
        ClaudeAiClient client({&network, [] { return QStringLiteral("sk-ant-teste"); }, server.endpoint()});
        bool called = false;
        client.send(request({AiTurn::user(QStringLiteral("oi"), {})}), [&called](const AiReply &) { called = true; });
        client.cancel();
        QTest::qWait(300);
        QVERIFY(!called);
    }

    void slowAnswerTimesOut()
    {
        FakeClaudeServer server;
        server.silent = true;
        QNetworkAccessManager network;
        ClaudeAiClient client({&network, [] { return QStringLiteral("sk-ant-teste"); }, server.endpoint(), {},
                               std::chrono::milliseconds(200)});
        std::optional<AiReply> reply;
        client.send(request({AiTurn::user(QStringLiteral("oi"), {})}), [&reply](const AiReply &r) { reply = r; });
        QTRY_VERIFY_WITH_TIMEOUT(reply.has_value(), WaitMs);
        QCOMPARE(reply->status, AiReply::Status::Failed);
        QVERIFY2(reply->error.contains(QStringLiteral("demorou")), qPrintable(reply->error));
    }

    void keyIsTrimmedMaskedAndCleared()
    {
        MemorySecretStore secrets;
        AssistantKey key(&secrets);
        QVERIFY(!key.present());
        QVERIFY(key.masked().isEmpty());
        QVERIFY(key.save(QStringLiteral("  sk-ant-api03-abcdwxyz \n")));
        QCOMPARE(key.value(), QStringLiteral("sk-ant-api03-abcdwxyz"));
        QCOMPARE(secrets.read(AssistantKey::SecretName), QStringLiteral("sk-ant-api03-abcdwxyz"));
        QCOMPARE(key.masked(), QStringLiteral("sk-ant-…wxyz"));
        QVERIFY(key.save(QStringLiteral("   ")));
        QVERIFY(!key.present());
    }

    void settingsRememberEnabledAndNeverShowTheWholeKey()
    {
        QTemporaryDir dir;
        QSettings settings(dir.filePath(QStringLiteral("fourclip.ini")), QSettings::IniFormat);
        MemorySecretStore secrets;
        {
            AssistantSettingsController assistant(&settings, &secrets);
            QVERIFY(!assistant.enabled()); // beta: desligado por padrão
            QSignalSpy keyChanged(&assistant, &AssistantSettingsController::keyChanged);
            assistant.setEnabled(true);
            QVERIFY(assistant.saveKey(QStringLiteral("sk-ant-api03-segredo1234")));
            QCOMPARE(keyChanged.size(), 1);
            QVERIFY(assistant.hasKey());
            QCOMPARE(assistant.maskedKey(), QStringLiteral("sk-ant-…1234"));
            QCOMPARE(assistant.key(), QStringLiteral("sk-ant-api03-segredo1234"));
        }
        AssistantSettingsController reopened(&settings, &secrets);
        QVERIFY(reopened.enabled());
        QVERIFY(reopened.hasKey());
        reopened.clearKey();
        QVERIFY(!reopened.hasKey());
        QVERIFY(secrets.read(AssistantKey::SecretName).isEmpty());
    }
};

QTEST_MAIN(TestClaudeClient)
#include "tst_claudeclient.moc"
