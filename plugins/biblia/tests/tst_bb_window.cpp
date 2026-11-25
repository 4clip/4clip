#include "HubFixture.h"

#include "BibleClient.h"
#include "FakeTransport.h"
#include "VersionDownloads.h"
#include "VersionsPanel.h"

#include <QTest>

using namespace fourclip;
using namespace fourclip::biblia;
using namespace fourclip::biblia::test;

namespace {

QVariantMap withVerse(const Passage &passage, int verse)
{
    QVariantMap map = passage.toMap();
    map.insert(QStringLiteral("verse"), verse);
    return map;
}

bool currentRow(const VerseListModel &model, int row)
{
    return model.data(model.index(row), VerseListModel::CurrentRole).toBool();
}

} // namespace

// O que a janela e a aba Bíblia pedem ao hub e ao painel de versões: começar no versículo
// escolhido, o motivo de uma recusa, a lista de versículos da leitura (modelo, sem refazer a cada
// tela), índice velho da fila e remover a versão que está no ar ou no preview.
class WindowTest : public QObject
{
    Q_OBJECT

private slots:
    // "Apresentar agora" com o versículo 4 escolhido (selo ESCOLHIDO) começa nele.
    void presentStartsAtTheChosenVerse()
    {
        HubFixture f;
        QVERIFY(f.loadMini());
        f.addInputs(1);
        QVERIFY(f.hub->present(withVerse(psalm23(1, 6), 4)));
        QCOMPARE(f.hub->reading().verse(), 4);
        QVERIFY(f.hub->present(withVerse(psalm23(1, 3), 6))); // fora da passagem: o começo
        QCOMPARE(f.hub->reading().verse(), 1);
        QVERIFY(f.hub->present(psalm23(2, 6).toMap()));
        QCOMPARE(f.hub->reading().verse(), 2);
    }

    void refusalSaysWhy()
    {
        HubFixture f;
        QVERIFY(f.loadMini());
        QVERIFY(!f.hub->present(psalm23().toMap()));
        QVERIFY(f.hub->refusal(psalm23().toMap()).contains(QStringLiteral("Adicione um input Bíblia")));
        f.addInputs(1);
        QVERIFY(f.hub->refusal(psalm23().toMap()).isEmpty());
        const Passage missing{QStringLiteral("outra"), QStringLiteral("PSA"), 23, 1, 2};
        QVERIFY(!f.hub->present(missing.toMap()));
        QVERIFY(f.hub->refusal(missing.toMap()).contains(QStringLiteral("versão")));
    }

    // Andar na passagem só muda o `current` das linhas (a lista e a rolagem ficam).
    void versesFollowTheReadingWithoutReset()
    {
        HubFixture f;
        QVERIFY(f.loadMini());
        f.addInputs(1);
        QVERIFY(f.hub->presentPassage(psalm23(1, 6)));
        const VerseListModel &verses = *f.hub->verses();
        QVERIFY(verses.count() > 1);
        QVERIFY(currentRow(verses, 0));
        QVERIFY(verses.data(verses.index(0), VerseListModel::InRangeRole).toBool());

        QSignalSpy reset(f.hub->verses(), &QAbstractItemModel::modelReset);
        QSignalSpy changed(f.hub->verses(), &QAbstractItemModel::dataChanged);
        QVERIFY(f.hub->jump(1, 2));
        QCOMPARE(reset.size(), 0);
        QCOMPARE(changed.size(), 2); // a linha que deixou de ser a atual e a nova
        QVERIFY(!currentRow(verses, 0));
        QVERIFY(currentRow(verses, 1));
    }

    // O delegate da fila na janela pode mandar um índice que já não existe.
    void openQueuedRejectsStaleIndex()
    {
        HubFixture f;
        QVERIFY(f.loadMini());
        f.addInputs(1);
        QVERIFY(f.hub->enqueuePassage(john3()));
        QVERIFY(!f.hub->openQueued(-1));
        QVERIFY(!f.hub->openQueued(5));
        QVERIFY(f.hub->openQueued(0));
        QCOMPARE(f.hub->reading().passage(), john3());
    }

    // Com um input Bíblia no ar ou no preview, a versão da leitura não sai; as outras saem.
    void versionOfTheReadingCannotBeRemovedOnAir()
    {
        HubFixture f;
        QVERIFY(f.loadMini());
        f.addInputs(1);
        QVERIFY(f.hub->presentPassage(psalm23()));
        plugincommon::FakeTransport transport;
        BibleClient client(&transport);
        VersionDownloads downloads(&client, f.store.get(), f.versions.get());
        f.host.onAir = {1};
        VersionsPanel panel(&downloads, f.store.get(), &f.host, f.hub.get());
        QVERIFY(panel.updateBlocked());
        QCOMPARE(panel.removeBlockedVersion(), Mini);
        QVERIFY(!panel.remove(Mini));
        QVERIFY(f.store->installedVersion(Mini));

        f.host.onAir.clear(); // remove() confere de novo antes de apagar
        QVERIFY(panel.remove(Mini));
        QVERIFY(panel.removeBlockedVersion().isEmpty());
        QVERIFY(!f.store->installedVersion(Mini));
    }
};

QTEST_MAIN(WindowTest)
#include "tst_bb_window.moc"
