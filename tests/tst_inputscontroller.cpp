#include "DemoProject.h"
#include "FakeEngine.h"
#include "InputModel.h"
#include "InputsController.h"
#include "OverlayController.h"
#include "SwitcherController.h"

#include <QSignalSpy>
#include <QTemporaryFile>
#include <QTest>

using namespace take;
using take::test::FakeEngine;

class TestInputsController : public QObject
{
    Q_OBJECT

private:
    FakeEngine *engine = nullptr;
    InputModel *inputs = nullptr;
    SwitcherController *switcher = nullptr;
    OverlayController *overlays = nullptr;
    InputsController *library = nullptr;

    static QVariantMap cameraDraft(const QString &name, const QString &device = QStringLiteral("cam-1"))
    {
        return {
            {QStringLiteral("kind"), int(InputKind::Camera)},
            {QStringLiteral("name"), name},
            {QStringLiteral("groups"), QStringList{QStringLiteral("cameras")}},
            {QStringLiteral("settings"), QVariantMap{{QStringLiteral("device"), device}}},
            {QStringLiteral("sourceLabel"), QStringLiteral("Câmera 1")},
        };
    }

private slots:
    void init()
    {
        engine = new FakeEngine(this);
        inputs = new InputModel(this);
        inputs->setInputs(makeDemoProject().inputs);
        switcher = new SwitcherController(engine, inputs, new TransitionsController(this), this);
        overlays = new OverlayController(engine, inputs, this);
        library = new InputsController(engine, inputs, switcher, overlays, this);
        switcher->reset(1, 4);
        overlays->reset({5, 9, NoInput, NoInput});
    }

    void cleanup()
    {
        delete library;
        delete overlays;
        delete switcher;
        delete inputs;
        delete engine;
    }

    void addCreatesInputWithNextIdAndDetail()
    {
        QSignalSpy added(library, &InputsController::inputAdded);

        const int id = library->add(cameraDraft(QStringLiteral("Câmera Púlpito 2")));

        QCOMPARE(id, 10);
        QCOMPARE(inputs->count(), 10);
        QCOMPARE(inputs->find(id)->detail, QStringLiteral("Câmera · Câmera 1"));
        QCOMPARE(engine->addedInputs, QList<InputId>{10});
        QCOMPARE(added.count(), 1);
        QVERIFY(library->lastError().isEmpty());
    }

    void invalidDraftIsRefusedWithReason()
    {
        const int id = library->add(cameraDraft(QStringLiteral("Sem câmera"), QString()));

        QCOMPARE(id, NoInput);
        QCOMPARE(inputs->count(), 9);
        QVERIFY(engine->addedInputs.isEmpty());
        QVERIFY(!library->lastError().isEmpty());
    }

    void unavailableKindIsRefused()
    {
        const QVariantMap draft{{QStringLiteral("kind"), int(InputKind::Browser)},
                                {QStringLiteral("name"), QStringLiteral("Chat")}};
        QCOMPARE(library->add(draft), NoInput);
        QVERIFY(library->check(draft).contains(QStringLiteral("navegador")));
    }

    void mediaRequiresAnExistingFile()
    {
        QVariantMap draft{{QStringLiteral("kind"), int(InputKind::Image)}, {QStringLiteral("name"), QStringLiteral("Logo")}};
        draft.insert(QStringLiteral("settings"), QVariantMap{{QStringLiteral("file"), QStringLiteral("/nao/existe.png")}});
        QVERIFY(!library->check(draft).isEmpty());

        QTemporaryFile file;
        QVERIFY(file.open());
        draft.insert(QStringLiteral("settings"), QVariantMap{{QStringLiteral("file"), file.fileName()}});
        QVERIFY(library->check(draft).isEmpty());
    }

    void renameKeepsKindAndDoesNotRebuildSource()
    {
        QVariantMap draft = library->draftFor(1);
        draft.insert(QStringLiteral("name"), QStringLiteral("Púlpito"));
        draft.insert(QStringLiteral("kind"), int(InputKind::Image)); // tentativa de trocar o tipo

        QVERIFY(library->update(1, draft));
        QCOMPARE(inputs->find(1)->name, QStringLiteral("Púlpito"));
        QCOMPARE(inputs->find(1)->kind, InputKind::Camera);
        QVERIFY(engine->updatedInputs.isEmpty()); // só o nome mudou
    }

    void changingSettingsRebuildsSource()
    {
        QVariantMap draft = library->draftFor(1);
        draft.insert(QStringLiteral("settings"), QVariantMap{{QStringLiteral("device"), QStringLiteral("cam-2")}});
        QVERIFY(library->update(1, draft));
        QCOMPARE(engine->updatedInputs, QList<InputId>{1});
    }

    void duplicateCopiesWithNewIdAndName()
    {
        const int copy = library->duplicate(4);
        QCOMPARE(copy, 10);
        QCOMPARE(inputs->find(copy)->name, QStringLiteral("Boas-vindas (cópia)"));
        QCOMPARE(inputs->find(copy)->slide.title, inputs->find(4)->slide.title);
    }

    void removingAnInputTakesItOffAirFirst()
    {
        library->remove(1); // está no program
        library->remove(9); // está no overlay 2

        QCOMPARE(switcher->programId(), NoInput);
        QCOMPARE(switcher->previewId(), 4);
        QCOMPARE(overlays->channels()[1], NoInput);
        QCOMPARE(overlays->channels()[0], 5);
        QCOMPARE(engine->removedInputs, (QList<InputId>{1, 9}));
        QCOMPARE(inputs->count(), 7);
    }

    void removingRenumbersFollowingInputs()
    {
        QSignalSpy changed(inputs, &QAbstractItemModel::dataChanged);
        library->remove(2);
        QCOMPARE(inputs->index(1).data(InputModel::NumberRole).toInt(), 2);
        QCOMPARE(inputs->index(1).data(InputModel::InputIdRole).toInt(), 3);
        QVERIFY(changed.count() > 0);
    }

    void newDraftSuggestsNumberedName()
    {
        const QVariantMap draft = library->newDraft(int(InputKind::Camera));
        QCOMPARE(draft.value(QStringLiteral("name")).toString(), QStringLiteral("Câmera 4"));
    }

    void nextAndPreviousGoToEngine()
    {
        library->next(7);
        library->previous(7);
        library->next(999); // input inexistente: ignorado
        QCOMPARE(engine->sequenceSteps, (QList<QPair<InputId, int>>{{7, +1}, {7, -1}}));
    }

    void devicesComeFromEngine()
    {
        const QVariantList cameras = library->devices(int(InputKind::Camera));
        QCOMPARE(cameras.size(), 1);
        QCOMPARE(cameras.constFirst().toMap().value(QStringLiteral("id")).toString(), QStringLiteral("cam-1"));
    }
};

QTEST_GUILESS_MAIN(TestInputsController)
#include "tst_inputscontroller.moc"
