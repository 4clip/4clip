#include "HubFixture.h"

#include "PlacarActions.h"
#include "ScoreboardDraftPreview.h"

#include <QFile>
#include <QImage>
#include <QTest>

using namespace fourclip;
using namespace fourclip::placar;
using namespace fourclip::placar::test;

namespace {

plugin::Draft draftOf(int id, const QVariantMap &state)
{
    return plugin::Draft {id, PlacarPlugin::ScoreboardType, state};
}

} // namespace

// Prévia do "Adicionar input": desenha o que o input novo mostraria (jogo do formulário, ou o
// jogo do preset) sem criar jogo, sem mexer no jogo existente e sem regravar quadro igual.
class DraftTest : public QObject
{
    Q_OBJECT

private:
    static std::unique_ptr<ScoreboardDraftPreview> previewOf(HubFixture &f)
    {
        return std::make_unique<ScoreboardDraftPreview>(&f.host, f.hub.get(),
                                                        f.host.storagePath() + QStringLiteral("/draft-frames"));
    }

private slots:
    void withoutGameDrawsTheFormGameAndCreatesNothing()
    {
        HubFixture f;
        auto preview = previewOf(f);
        QVariantMap state = draftState(QStringLiteral("volleyball"));
        state.insert(QStringLiteral("layout"), QStringLiteral("full"));
        preview->show(draftOf(7, state));
        QCOMPARE(f.host.draftFrames.size(), 1);
        QCOMPARE(f.host.draftFrames.constFirst().first, 7);
        const QImage image(f.host.draftFrames.constFirst().second);
        QCOMPARE(image.size(), QSize(1920, 1080));
        QCOMPARE(qAlpha(image.pixel(5, 5)), 255); // tela cheia
        QVERIFY(!f.hub->hasMatch());
        QVERIFY(f.host.refs.isEmpty());
        QVERIFY(f.host.states.isEmpty());
    }

    void withGameDrawsThatGameWithoutChangingIt()
    {
        HubFixture f;
        f.addInput(1, draftState());
        QVERIFY(f.run(Actions::HomePlus));
        const QVariantMap before = f.stateOf(1);
        const QString uid = f.hub->match().uid();
        auto preview = previewOf(f);
        preview->show(draftOf(3, draftState(QStringLiteral("basketball"))));
        QCOMPARE(f.host.draftFrames.size(), 1);
        QVERIFY(!f.host.draftFrames.constFirst().second.isEmpty());
        QCOMPARE(f.stateOf(1), before);
        QCOMPARE(f.hub->match().uid(), uid);
        QCOMPARE(f.hub->match().setup().sport, Sport::Football);
    }

    void sameFrameIsNotWrittenAgainButChangesAre()
    {
        HubFixture f;
        f.addInput(1, draftState());
        f.addInput(2);
        auto preview = previewOf(f);
        preview->show(draftOf(1, {}));
        QCOMPARE(f.host.draftFrames.size(), 1);
        f.hub->setLook(2, ScoreboardLook {ScoreboardLook::Layout::FullScreen, ScoreboardLook::Corner::TopLeft});
        QCOMPARE(f.host.draftFrames.size(), 1); // o hub mudou, a prévia não
        QVERIFY(f.run(Actions::AwayPlus));
        QCOMPARE(f.host.draftFrames.size(), 2); // o jogo mudou: o input novo mostraria isso
    }

    void clearStopsSendingFrames()
    {
        HubFixture f;
        f.addInput(1, draftState());
        auto preview = previewOf(f);
        preview->show(draftOf(1, {}));
        preview->clear();
        QVERIFY(f.run(Actions::HomePlus));
        QCOMPARE(f.host.draftFrames.size(), 1);
    }
};

QTEST_MAIN(DraftTest)
#include "tst_sb_draft.moc"
