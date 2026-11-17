#include "DemoProject.h"
#include "GroupModel.h"
#include "InputFilterModel.h"
#include "InputModel.h"

#include <QSignalSpy>
#include <QTest>

using namespace take;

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
