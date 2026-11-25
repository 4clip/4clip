#include "HubFixture.h"

#include "Actions.h"
#include "BibleDraftPreview.h"

#include <QFileInfo>
#include <QImage>
#include <QTest>

using namespace fourclip;
using namespace fourclip::biblia;
using namespace fourclip::biblia::test;

namespace {

plugin::Draft draftWith(int id, const QVariantMap &state)
{
    return {id, QStringLiteral("bible"), state};
}

QVariantMap firstPassage(const Passage &passage, int verse)
{
    QVariantMap map = passage.toMap();
    map.insert(QStringLiteral("verse"), verse);
    return map;
}

} // namespace

// Prévia do "Adicionar input": o quadro do rascunho, sem mexer na leitura, na fila nem nos inputs.
class DraftTest : public QObject
{
    Q_OBJECT

private slots:
    void drawsTheChosenVerseWithoutTouchingTheReading()
    {
        HubFixture f;
        QVERIFY(f.loadMini());
        f.addInputs(1);
        const QVariantMap savedBefore = f.host.refs.constFirst().state;
        const BibleReading readingBefore = f.hub->reading();
        BibleDraftPreview preview(&f.host, f.hub.get(), f.versions.get(), f.host.storagePath() + QStringLiteral("/draft"));
        preview.show(draftWith(7, {{QStringLiteral("style"), QVariantMap{{QStringLiteral("model"), QStringLiteral("full")}}},
                                   {QStringLiteral("firstPassage"), firstPassage(psalm23(), 2)}}));
        QCOMPARE(f.host.draftFrames.size(), 1);
        QCOMPARE(f.host.draftFrames.constFirst().first, 7);
        const QString frame = f.host.draftFrames.constFirst().second;
        QVERIFY(QFileInfo::exists(frame));
        QCOMPARE(QImage(frame).size(), QSize(1920, 1080));
        QVERIFY(f.hub->reading() == readingBefore);
        QCOMPARE(f.hub->queue()->count(), 0);
        QCOMPARE(f.host.refs.constFirst().state, savedBefore);
    }

    void withoutPassageUsesTheReadingAndSkipsEqualFrames()
    {
        HubFixture f;
        QVERIFY(f.loadMini());
        f.addInputs(1);
        BibleDraftPreview preview(&f.host, f.hub.get(), f.versions.get(), f.host.storagePath() + QStringLiteral("/draft"));
        preview.show(draftWith(1, {}));
        QCOMPARE(f.host.draftFrames.size(), 1);
        QVERIFY(f.host.draftFrames.constLast().second.isEmpty()); // nada sendo lido
        QVERIFY(f.hub->presentPassage(psalm23()));
        QCOMPARE(f.host.draftFrames.size(), 2);
        QVERIFY(!f.host.draftFrames.constLast().second.isEmpty());
        f.hub->versionsChanged(); // redesenho sem mudança: o quadro não é regravado
        QCOMPARE(f.host.draftFrames.size(), 2);
        preview.clear();
        QVERIFY(f.hub->runAction(Actions::Next, 1));
        QCOMPARE(f.host.draftFrames.size(), 2); // rascunho fechado: nada mais
    }

    void versionStillLoadingSendsEmptyThenTheFrame()
    {
        HubFixture f;
        QVERIFY(f.installMini());
        f.addInputs(1);
        BibleDraftPreview preview(&f.host, f.hub.get(), f.versions.get(), f.host.storagePath() + QStringLiteral("/draft"));
        preview.show(draftWith(3, {{QStringLiteral("firstPassage"), firstPassage(psalm23(), 1)}}));
        QCOMPARE(f.host.draftFrames.size(), 1);
        QVERIFY(f.host.draftFrames.constFirst().second.isEmpty());
        QTRY_COMPARE(f.host.draftFrames.size(), 2);
        QCOMPARE(f.host.draftFrames.constLast().first, 3);
        QVERIFY(QFileInfo::exists(f.host.draftFrames.constLast().second));
        QVERIFY(!f.hub->reading().passage().isValid());
    }
};

QTEST_MAIN(DraftTest)
#include "tst_bb_draft.moc"
