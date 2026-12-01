#include "DemoProject.h"
#include "Engine.h"
#include "GroupModel.h"
#include "InputFilterModel.h"
#include "InputModel.h"

#include <QSignalSpy>
#include <QTest>

#include <utility>

using namespace fourclip;

class TestInputModels : public QObject
{
    Q_OBJECT

private:
    Project project;
    InputModel *inputs = nullptr;
    InputFilterModel *filter = nullptr;
    GroupModel *groups = nullptr;

    QList<InputId> visibleIds() const
    {
        QList<InputId> ids;
        for (int row = 0; row < filter->rowCount(); ++row)
            ids.append(filter->index(row, 0).data(InputModel::InputIdRole).toInt());
        return ids;
    }

private slots:
    void firstOfKindFollowsGridOrder()
    {
        InputModel model;
        QCOMPARE(model.firstOfKind(InputKind::Title), NoInput);
        QList<Input> list;
        for (const auto &[id, kind] : {std::pair{1, InputKind::Camera}, {2, InputKind::Title}, {3, InputKind::Title}}) {
            Input input;
            input.id = id;
            input.kind = kind;
            list.append(input);
        }
        model.setInputs(list);
        QCOMPARE(model.firstOfKind(InputKind::Title), 2);
        QCOMPARE(model.firstOfKind(InputKind::Image), NoInput);
        QVERIFY(model.move(3, 0));
        QCOMPARE(model.firstOfKind(InputKind::Title), 3);
    }

    void moveChangesOrderAndNumbersWithoutReset()
    {
        InputModel model;
        model.setInputs(makeDemoProject().inputs);
        QSignalSpy moved(&model, &QAbstractItemModel::rowsMoved);
        QSignalSpy reset(&model, &QAbstractItemModel::modelReset);

        QVERIFY(model.move(9, 0)); // "Logo da igreja" vira o primeiro
        QCOMPARE(model.inputs().first().id, 9);
        QCOMPARE(model.label(9), QStringLiteral("1 · Logo da igreja"));
        QCOMPARE(moved.size(), 1);
        QCOMPARE(reset.size(), 0);

        QVERIFY(model.move(9, model.count() - 1));
        QCOMPARE(model.inputs().last().id, 9);
        QVERIFY(!model.move(9, model.count()));
        QVERIFY(!model.move(999, 0));
        QVERIFY(!model.move(9, model.count() - 1)); // já está lá
    }

    void mediaStatusNotifiesOnlyOnChange()
    {
        InputModel model;
        model.setInputs(makeDemoProject().inputs);
        QSignalSpy changed(&model, &QAbstractItemModel::dataChanged);
        model.setMediaStatus(6, 1000, 18000, int(MediaState::Playing));
        model.setMediaStatus(6, 1000, 18000, int(MediaState::Playing));
        QCOMPARE(changed.size(), 1);
        const QModelIndex row = model.index(5); // input 6, "Vinheta de abertura"
        QCOMPARE(model.data(row, InputModel::MediaDurationRole).toInt(), 18000);
    }

    void init()
    {
        project = makeDemoProject();
        inputs = new InputModel(this);
        inputs->setInputs(project.inputs);
        filter = new InputFilterModel(this);
        filter->setSourceModel(inputs);
        groups = new GroupModel(inputs, this);
        groups->setGroups(project.groups);
    }

    void cleanup()
    {
        delete groups;
        delete filter;
        delete inputs;
    }

    void numberFollowsGridOrder()
    {
        QCOMPARE(inputs->count(), 9);
        QCOMPARE(inputs->index(0).data(InputModel::NumberRole).toInt(), 1);
        QCOMPARE(inputs->label(4), QStringLiteral("4 · Boas-vindas"));
        QVERIFY(inputs->label(999).isEmpty()); // o QML mostra "Nenhum input"
    }

    void getReturnsAllRolesOrEmpty()
    {
        const QVariantMap title = inputs->get(4);
        QCOMPARE(title.value(QStringLiteral("name")).toString(), QStringLiteral("Boas-vindas"));
        QCOMPARE(title.value(QStringLiteral("kind")).toInt(), int(InputKind::Title));
        QVERIFY(!title.value(QStringLiteral("slideTitle")).toString().isEmpty());
        QVERIFY(inputs->get(999).isEmpty());
        QVERIFY(inputs->frameOf(1).isEmpty());
        inputs->setFrame(1, QStringLiteral("file:///tmp/quadro.png"));
        QCOMPARE(inputs->frameOf(1), QStringLiteral("file:///tmp/quadro.png"));
    }

    void toggleMuteNotifiesOnlyMutedRole()
    {
        QSignalSpy spy(inputs, &QAbstractItemModel::dataChanged);
        inputs->toggleMute(1);
        QCOMPARE(spy.count(), 1);
        const auto roles = spy.constFirst().at(2).value<QList<int>>();
        QCOMPARE(roles, QList<int>{InputModel::MutedRole});
        QVERIFY(inputs->find(1)->muted);
    }

    // Botão direito no cartão: só o papel do minimizado muda (a grade não refaz o resto).
    void setMinimizedNotifiesOnlyItsRole()
    {
        QSignalSpy spy(inputs, &QAbstractItemModel::dataChanged);
        QVERIFY(inputs->setMinimized(1, true));
        QCOMPARE(spy.count(), 1);
        QCOMPARE(spy.constFirst().at(2).value<QList<int>>(), QList<int>{InputModel::MinimizedRole});
        QVERIFY(inputs->find(1)->minimized);
        QVERIFY(!inputs->setMinimized(1, true)); // já estava: nada a avisar
        QVERIFY(!inputs->setMinimized(999, true));
        QCOMPARE(spy.count(), 1);
    }

    void filterByGroup()
    {
        QCOMPARE(visibleIds().size(), 9);

        filter->setGroup(QStringLiteral("cameras"));
        QCOMPARE(visibleIds(), (QList<InputId>{1, 2, 3}));

        filter->setGroup(QStringLiteral("avisos"));
        QCOMPARE(visibleIds(), (QList<InputId>{7, 8, 9}));

        filter->setGroup({});
        QCOMPARE(visibleIds().size(), 9);
    }

    void filterBySearchIgnoresCase()
    {
        filter->setSearch(QStringLiteral("câmera"));
        QCOMPARE(visibleIds(), (QList<InputId>{1, 2, 3}));

        filter->setSearch(QStringLiteral("PDF")); // busca também na linha de detalhe
        QCOMPARE(visibleIds(), (QList<InputId>{8}));

        filter->setSearch(QStringLiteral("   "));
        QCOMPARE(visibleIds().size(), 9);
    }

    void groupAndSearchCombine()
    {
        filter->setGroup(QStringLiteral("louvor"));
        filter->setSearch(QStringLiteral("câmera"));
        QCOMPARE(visibleIds(), (QList<InputId>{3}));
    }

    void groupCountsFollowInputs()
    {
        QCOMPARE(groups->rowCount(), 4);
        QCOMPARE(groups->index(0).data(GroupModel::KeyRole).toString(), QStringLiteral("cameras"));
        QCOMPARE(groups->index(0).data(GroupModel::CountRole).toInt(), 3);

        QSignalSpy spy(groups, &QAbstractItemModel::dataChanged);
        QList<Input> fewer = project.inputs.mid(0, 2);
        inputs->setInputs(fewer);
        QVERIFY(spy.count() > 0);
        QCOMPARE(groups->index(0).data(GroupModel::CountRole).toInt(), 2);
    }
};

QTEST_GUILESS_MAIN(TestInputModels)
#include "tst_inputmodels.moc"
