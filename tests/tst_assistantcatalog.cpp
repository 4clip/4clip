#include "ActionCatalog.h"
#include "ActionSummary.h"
#include "ApiTestRig.h"
#include "AssistantCalls.h"
#include "AssistantMessagesModel.h"

#include <QJsonArray>
#include <QSet>
#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using fourclip::test::ApiTestRig;

// O cadastro de ações do assistente: cada ação é uma função da API que existe, com permissão
// que o assistente tem, nível de risco e parâmetros no formato que a IA recebe.
class TestAssistantCatalog : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<ApiTestRig> rig;
    ActionCatalog catalog;

    const AssistantAction &action(const QString &tool) const
    {
        const AssistantAction *found = catalog.find(tool);
        Q_ASSERT(found);
        return *found;
    }

private slots:
    void init() { rig = std::make_unique<ApiTestRig>(); }
    void cleanup() { rig.reset(); }

    void everyActionRunsAnExistingApiFunction()
    {
        const QStringList names = rig->functions->names();
        for (const AssistantAction &each : catalog.actions())
            QVERIFY2(names.contains(each.function.toLower()), qPrintable(each.tool));
    }

    void theAssistantHasPermissionForEveryAction()
    {
        for (const AssistantAction &each : catalog.actions()) {
            const std::optional<ApiPermission> permission = rig->functions->permissionOf(each.function);
            QVERIFY(permission);
            QVERIFY2(AssistantCalls::defaultPermissions().testFlag(*permission), qPrintable(each.tool));
        }
    }

    void audioIsLeftOutOfTheFirstVersion()
    {
        QVERIFY(!AssistantCalls::defaultPermissions().testFlag(ApiPermission::Audio));
        for (const AssistantAction &each : catalog.actions())
            QVERIFY2(!each.function.contains(QStringLiteral("Audio")) && !each.function.contains(QStringLiteral("Volume")),
                     qPrintable(each.tool));
    }

    void toolsAreUniqueStrictAndIncludeTheChoice()
    {
        QSet<QString> names;
        for (const QJsonValue &each : catalog.tools()) {
            const QJsonObject tool = each.toObject();
            const QString name = tool.value(QStringLiteral("name")).toString();
            QVERIFY2(!names.contains(name), qPrintable(name));
            names.insert(name);
            QVERIFY(tool.value(QStringLiteral("strict")).toBool());
            const QJsonObject schema = tool.value(QStringLiteral("input_schema")).toObject();
            QCOMPARE(schema.value(QStringLiteral("additionalProperties")).toBool(true), false);
            const QJsonObject properties = schema.value(QStringLiteral("properties")).toObject();
            for (const QJsonValue &required : schema.value(QStringLiteral("required")).toArray())
                QVERIFY2(properties.contains(required.toString()), qPrintable(name));
        }
        QVERIFY(names.contains(ActionCatalog::AskChoiceTool));
        QVERIFY(names.contains(QStringLiteral("PreviewInput")));
        QVERIFY(names.contains(QStringLiteral("BibleOpen")));
    }

    void availableKeepsOnlyExistingFunctions()
    {
        const ActionCatalog onlyCut = catalog.available({QStringLiteral("cut")});
        QCOMPARE(onlyCut.actions().size(), 1);
        QCOMPARE(onlyCut.actions().first().tool, QStringLiteral("Cut"));
    }

    void risksDecideTheConfirmation()
    {
        QCOMPARE(action(QStringLiteral("HymnSearch")).risk, ActionRisk::Read);
        QCOMPARE(action(QStringLiteral("PreviewInput")).risk, ActionRisk::Prepare);
        QCOMPARE(action(QStringLiteral("HymnStanza")).risk, ActionRisk::Navigate);
        QCOMPARE(action(QStringLiteral("Fade")).risk, ActionRisk::OnAir);
        QCOMPARE(action(QStringLiteral("StartStreaming")).risk, ActionRisk::OnAir);
        QCOMPARE(action(QStringLiteral("StopStreaming")).risk, ActionRisk::Stop);
        QVERIFY(!needsConfirmation(ActionRisk::Prepare));
        QVERIFY(!needsConfirmation(ActionRisk::Navigate));
        QVERIFY(needsConfirmation(ActionRisk::OnAir));
        QVERIFY(needsConfirmation(ActionRisk::Stop));
    }

    void paramsConvertIntegersToText()
    {
        QString error;
        const auto params = ActionCatalog::params(
            action(QStringLiteral("Fade")),
            {{QStringLiteral("input"), QStringLiteral("Câmera Geral")}, {QStringLiteral("duration"), 800}}, &error);
        QVERIFY(params);
        QCOMPARE(params->value(QStringLiteral("input")), QStringLiteral("Câmera Geral"));
        QCOMPARE(params->value(QStringLiteral("duration")), QStringLiteral("800"));
    }

    void paramsIncludeTheFixedOnes()
    {
        QString error;
        const auto params = ActionCatalog::params(action(QStringLiteral("BibleOpen")),
                                                  {{QStringLiteral("reference"), QStringLiteral("Jo 3:16")}}, &error);
        QVERIFY(params);
        QCOMPARE(action(QStringLiteral("BibleOpen")).function, QStringLiteral("PluginAction"));
        QCOMPARE(params->value(QStringLiteral("action")), QStringLiteral("biblia.open"));
        QCOMPARE(params->value(QStringLiteral("reference")), QStringLiteral("Jo 3:16"));
    }

    void paramsRejectWhatTheFunctionWouldNotUnderstand_data()
    {
        QTest::addColumn<QString>("tool");
        QTest::addColumn<QJsonObject>("input");
        QTest::newRow("falta obrigatório") << QStringLiteral("PreviewInput") << QJsonObject{};
        QTest::newRow("parâmetro a mais") << QStringLiteral("Cut")
                                          << QJsonObject{{QStringLiteral("speed"), QStringLiteral("rápido")}};
        QTest::newRow("texto no lugar de número")
            << QStringLiteral("Fade") << QJsonObject{{QStringLiteral("duration"), QStringLiteral("lento")}};
        QTest::newRow("número quebrado") << QStringLiteral("Fade") << QJsonObject{{QStringLiteral("duration"), 1.5}};
        QTest::newRow("texto vazio") << QStringLiteral("PreviewInput")
                                     << QJsonObject{{QStringLiteral("input"), QStringLiteral("  ")}};
    }

    void paramsRejectWhatTheFunctionWouldNotUnderstand()
    {
        QFETCH(QString, tool);
        QFETCH(QJsonObject, input);
        QString error;
        QVERIFY(!ActionCatalog::params(action(tool), input, &error));
        QVERIFY(!error.isEmpty());
    }

    void summaryNamesTheInput()
    {
        const ApiParams params{{QStringLiteral("input"), QStringLiteral("2")}, {QStringLiteral("duration"), QStringLiteral("500")}};
        QCOMPARE(ActionSummary::of(action(QStringLiteral("Fade")), params, *rig->inputs),
                 QStringLiteral("Fade · Câmera Geral · 500 ms"));
        QCOMPARE(ActionSummary::of(action(QStringLiteral("HymnStanza")), {{QStringLiteral("value"), QStringLiteral("chorus")}},
                                   *rig->inputs),
                 QStringLiteral("Estrofe · refrão"));
    }

    void messagesResolveOnlyWhatChanged()
    {
        AssistantMessagesModel model;
        const int first = model.append(AssistantMessage::of(AssistantMessage::Kind::User, QStringLiteral("oi")));
        const int card = model.append(AssistantMessage::of(AssistantMessage::Kind::Confirm, QStringLiteral("Corte"), {},
                                                           AssistantMessage::State::Pending));
        QCOMPARE(card, first + 1);
        QCOMPARE(model.data(model.index(1), AssistantMessagesModel::KindRole).toString(), QStringLiteral("confirm"));
        QSignalSpy changed(&model, &QAbstractItemModel::dataChanged);
        QVERIFY(model.resolve(card, AssistantMessage::State::Done));
        QCOMPARE(changed.size(), 1);
        QCOMPARE(changed.first().at(2).value<QList<int>>(), QList<int>{AssistantMessagesModel::StateRole});
        QCOMPARE(model.data(model.index(1), AssistantMessagesModel::StateRole).toString(), QStringLiteral("done"));
        QVERIFY(model.resolve(card, AssistantMessage::State::Done));
        QCOMPARE(changed.size(), 1);
        QVERIFY(!model.resolve(999, AssistantMessage::State::Done));
    }
};

QTEST_MAIN(TestAssistantCatalog)
#include "tst_assistantcatalog.moc"
