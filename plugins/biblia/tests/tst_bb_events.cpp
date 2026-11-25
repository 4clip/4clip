#include "HubFixture.h"

#include "Actions.h"
#include "BibleEvents.h"
#include "BibleState.h"

#include <QTest>

using namespace fourclip;
using namespace fourclip::biblia;
using namespace fourclip::biblia::test;

namespace {

int countEvents(const plugincommon::test::FakeHost &host)
{
    int count = 0;
    for (const auto &event : host.events)
        count += event.first == BibleEvents::BibleChanged ? 1 : 0;
    return count;
}

} // namespace

// bible.changed uma vez por passagem ou versículo (nada por parte, ocultar/mostrar, redesenho ou
// preset aberto) e o "bible" do state da API.
class EventsTest : public QObject
{
    Q_OBJECT

private slots:
    void declarationHasTheContractFields()
    {
        const plugin::Event event = BibleEvents::declaration();
        QCOMPARE(event.name, QStringLiteral("bible.changed"));
        QCOMPARE(event.group, QStringLiteral("church"));
        for (const char *key : {"version", "reference", "book", "chapter", "verse", "text"})
            QVERIFY(event.example.contains(QLatin1String(key)));
    }

    void publishesOncePerVerseWithTheVerseText()
    {
        HubFixture f;
        QVERIFY(f.loadMini());
        f.addInputs(1);
        QCOMPARE(countEvents(f.host), 0);
        QVERIFY(f.hub->presentPassage(psalm23()));
        QCOMPARE(countEvents(f.host), 1);
        const QVariantMap data = f.host.events.constLast().second;
        QCOMPARE(data.value(QStringLiteral("version")).toString(), QStringLiteral("BT"));
        QCOMPARE(data.value(QStringLiteral("reference")).toString(), QStringLiteral("Salmos 23:1"));
        QCOMPARE(data.value(QStringLiteral("book")).toString(), QStringLiteral("PSA"));
        QCOMPARE(data.value(QStringLiteral("chapter")).toInt(), 23);
        QCOMPARE(data.value(QStringLiteral("verse")).toInt(), 1);
        QCOMPARE(data.value(QStringLiteral("text")).toString(), verseText(QStringLiteral("PSA"), 23, 1));

        QVERIFY(f.hub->runAction(Actions::Next, 1)); // 2
        QVERIFY(f.hub->runAction(Actions::Next, 1)); // 3
        QVERIFY(f.hub->runAction(Actions::Next, 1)); // 4, primeira parte
        QCOMPARE(countEvents(f.host), 4);
        QVERIFY(screensOf(psalm23()).size() > 6); // o versículo 4 é dividido
        QVERIFY(f.hub->runAction(Actions::Next, 1)); // 4, segunda parte: mesmo versículo
        QCOMPARE(f.hub->reading().verse(), 4);
        QCOMPARE(countEvents(f.host), 4);
    }

    void hideShowRedrawAndReopenDoNotPublish()
    {
        HubFixture f;
        QVERIFY(f.loadMini());
        f.addInputs(1);
        QVERIFY(f.hub->presentPassage(psalm23()));
        const int before = countEvents(f.host);
        QVERIFY(f.hub->runAction(Actions::Stop, 1));
        QVERIFY(f.hub->runAction(Actions::Present, 1));
        f.hub->versionsChanged();
        f.hub->setInputStyle(1, {{QStringLiteral("model"), QStringLiteral("full")}});
        f.hub->syncInputs(); // como ao abrir o preset de novo
        QCOMPARE(countEvents(f.host), before);
    }

    void stateDescribesTheReadingAndLeavesWithoutInputs()
    {
        HubFixture f;
        QVERIFY(f.loadMini());
        f.addInputs(2);
        QVERIFY(f.host.states.contains(BibleState::Key));
        QVERIFY(f.host.states.value(BibleState::Key).value(QStringLiteral("reference")).isNull());
        QVERIFY(f.hub->presentPassage(psalm23()));
        QVERIFY(f.hub->enqueuePassage(john3()));
        const QVariantMap state = f.host.states.value(BibleState::Key);
        QCOMPARE(state.value(QStringLiteral("input")).toInt(), 1);
        QCOMPARE(state.value(QStringLiteral("version")).toString(), QStringLiteral("BT"));
        QCOMPARE(state.value(QStringLiteral("versionName")).toString(), QStringLiteral("Bíblia de Teste"));
        QCOMPARE(state.value(QStringLiteral("reference")).toString(), QStringLiteral("Salmos 23:1–6"));
        QCOMPARE(state.value(QStringLiteral("book")).toString(), QStringLiteral("PSA"));
        QCOMPARE(state.value(QStringLiteral("chapter")).toInt(), 23);
        QCOMPARE(state.value(QStringLiteral("start")).toInt(), 1);
        QCOMPARE(state.value(QStringLiteral("end")).toInt(), 6);
        QCOMPARE(state.value(QStringLiteral("verse")).toInt(), 1);
        QVERIFY(state.value(QStringLiteral("visible")).toBool());
        QCOMPARE(state.value(QStringLiteral("screen")).toInt(), 1);
        QCOMPARE(state.value(QStringLiteral("screens")).toInt(), int(screensOf(psalm23()).size()));
        const QVariantList queue = state.value(QStringLiteral("queue")).toList();
        QCOMPARE(queue.size(), 2);
        QCOMPARE(queue.at(0).toMap().value(QStringLiteral("reference")).toString(), QStringLiteral("Salmos 23:1–6 · BT"));
        QVERIFY(queue.at(0).toMap().value(QStringLiteral("current")).toBool());
        QVERIFY(!queue.at(1).toMap().value(QStringLiteral("current")).toBool());

        f.host.refs.clear();
        f.hub->syncInputs();
        QVERIFY(!f.host.states.contains(BibleState::Key));
    }
};

QTEST_MAIN(EventsTest)
#include "tst_bb_events.moc"
