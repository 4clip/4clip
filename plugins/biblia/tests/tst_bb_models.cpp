#include "HubFixture.h"

#include "BiblePicker.h"
#include "PassageQueueModel.h"
#include "VerseListModel.h"

#include <QSignalSpy>
#include <QTest>

using namespace fourclip;
using namespace fourclip::biblia;
using namespace fourclip::biblia::test;

namespace {

QList<int> rolesOf(const QList<QVariant> &signal)
{
    return signal.at(2).value<QList<int>>();
}

} // namespace

// Modelos do app/ e o seletor de passagem (regras do mockup AddBible).
class ModelsTest : public QObject
{
    Q_OBJECT

private slots:
    void verseListOnlySignalsRangeAndCurrent()
    {
        VerseListModel model;
        model.setVerses(samples::miniPackage().chapter(QStringLiteral("PSA"), 23));
        QCOMPARE(model.rowCount(), 6);
        QSignalSpy reset(&model, &QAbstractItemModel::modelReset);
        QSignalSpy changed(&model, &QAbstractItemModel::dataChanged);
        model.setRange(1, 3, 1);
        QCOMPARE(reset.size(), 0);
        QCOMPARE(changed.size(), 3); // linhas 1, 2 e 3 entram na faixa
        QCOMPARE(rolesOf(changed.at(0)), QList<int>({VerseListModel::InRangeRole, VerseListModel::CurrentRole}));
        QCOMPARE(rolesOf(changed.at(1)), QList<int>({VerseListModel::InRangeRole}));

        changed.clear();
        model.setRange(1, 3, 2); // só o atual muda
        QCOMPARE(changed.size(), 2);
        for (const QList<QVariant> &signal : std::as_const(changed))
            QCOMPARE(rolesOf(signal), QList<int>({VerseListModel::CurrentRole}));
        QVERIFY(model.data(model.index(1), VerseListModel::CurrentRole).toBool());
        QVERIFY(!model.data(model.index(0), VerseListModel::CurrentRole).toBool());

        model.setVerses(samples::miniPackage().chapter(QStringLiteral("PSA"), 23)); // igual: nada
        QCOMPARE(reset.size(), 0);
    }

    void pickerFollowsTheMockupRules()
    {
        HubFixture f;
        QVERIFY(f.loadMini());
        BiblePicker picker;
        picker.setLibrary(f.versions.get());
        picker.setVersionId(Mini);
        QCOMPARE(picker.books()->count(), 4);
        QCOMPARE(picker.bookCode(), QStringLiteral("PSA"));
        QCOMPARE(picker.chapter(), 23);
        QCOMPARE(picker.start(), 1);
        QCOMPARE(picker.end(), 1);
        QVERIFY(picker.valid());

        QVERIFY(picker.goTo(QStringLiteral("Sl 23.1-3")));
        QCOMPARE(picker.reference(), QStringLiteral("Salmos 23:1–3"));
        QCOMPARE(picker.compactReference(), QStringLiteral("Sl 23:1–3"));
        QCOMPARE(picker.referenceHint(), QStringLiteral("Entendido: Salmos 23:1–3"));
        QCOMPARE(picker.current(), 1);

        picker.pickVerse(2); // dentro da faixa: vira o atual
        QCOMPARE(picker.current(), 2);
        QCOMPARE(picker.end(), 3);
        picker.pickVerse(5); // fora: a faixa vira só ele
        QCOMPARE(picker.start(), 5);
        QCOMPARE(picker.end(), 5);
        QCOMPARE(picker.current(), 5);
        QCOMPARE(picker.passage().value(QStringLiteral("verse")).toInt(), 5);

        QVERIFY(!picker.goTo(QStringLiteral("Xyz 1:1")));
        QVERIFY(picker.referenceError());
        QCOMPARE(picker.start(), 5); // a seleção não muda

        QVERIFY(picker.goTo(QStringLiteral("4 Macabeus 8:28"))); // versículo combinado: encaixa
        QCOMPARE(picker.start(), 28);
        QCOMPARE(picker.end(), 29);
        QVERIFY(!picker.referenceError());

        picker.setBookCode(QStringLiteral("JHN")); // livro novo: capítulo 1 dele, faixa 1–1
        QCOMPARE(picker.chapter(), 3);
        QCOMPARE(picker.start(), 1);
        QCOMPARE(picker.end(), 1);
        QCOMPARE(picker.verseCount(), 35); // o 17 não tem texto
    }

    void queueRowsCarryReferenceAndDetail()
    {
        HubFixture f;
        QVERIFY(f.loadMini());
        f.addInputs(1);
        QVERIFY(f.hub->presentPassage(psalm23()));
        QVERIFY(f.hub->enqueuePassage(john3(16, 16)));
        PassageQueueModel *queue = f.hub->queue();
        QCOMPARE(queue->count(), 2);
        QCOMPARE(queue->data(queue->index(0), PassageQueueModel::ReferenceRole).toString(),
            QStringLiteral("Salmos 23:1–6 · BT"));
        QCOMPARE(queue->data(queue->index(0), PassageQueueModel::CompactRole).toString(), QStringLiteral("Sl 23:1–6"));
        QCOMPARE(queue->data(queue->index(0), PassageQueueModel::DetailRole).toString(), QStringLiteral("BT · 6 versículos"));
        QCOMPARE(queue->data(queue->index(1), PassageQueueModel::DetailRole).toString(), QStringLiteral("BT · 1 versículo"));
        QVERIFY(queue->data(queue->index(0), PassageQueueModel::CurrentRole).toBool());

        QSignalSpy reset(queue, &QAbstractItemModel::modelReset);
        QSignalSpy changed(queue, &QAbstractItemModel::dataChanged);
        QVERIFY(f.hub->openQueued(1)); // só o "atual" muda nas duas linhas
        QCOMPARE(reset.size(), 0);
        QCOMPARE(changed.size(), 2);
        QCOMPARE(rolesOf(changed.at(0)), QList<int>({PassageQueueModel::CurrentRole}));
    }
};

QTEST_MAIN(ModelsTest)
#include "tst_bb_models.moc"
