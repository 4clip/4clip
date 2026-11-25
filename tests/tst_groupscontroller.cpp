#include "DemoProject.h"
#include "GroupModel.h"
#include "GroupsController.h"
#include "InputModel.h"

#include <QSignalSpy>
#include <QTest>

using namespace fourclip;

// Abas de inputs: criar, renomear, cor, ordem, apagar e quem está em cada aba.
class TestGroupsController : public QObject
{
    Q_OBJECT

private:
    InputModel *inputs = nullptr;
    GroupModel *groups = nullptr;
    GroupsController *controller = nullptr;

    QStringList keys() const
    {
        QStringList list;
        for (const Group &group : groups->groups())
            list.append(group.key);
        return list;
    }

private slots:
    void init()
    {
        const Project demo = makeDemoProject();
        inputs = new InputModel(this);
        inputs->setInputs(demo.inputs);
        groups = new GroupModel(inputs, this);
        groups->setGroups(demo.groups); // cameras, louvor, palavra, avisos
        controller = new GroupsController(groups, inputs, this);
    }

    void cleanup()
    {
        delete controller;
        delete groups;
        delete inputs;
    }

    void createAddsAUniqueTabWithAFreeColor()
    {
        QSignalSpy inserted(groups, &QAbstractItemModel::rowsInserted);
        QSignalSpy reset(groups, &QAbstractItemModel::modelReset);

        const QString first = controller->create();
        const QString second = controller->create();

        QVERIFY(first != second);
        QCOMPARE(groups->find(first)->label, QStringLiteral("Nova aba"));
        QCOMPARE(groups->find(second)->label, QStringLiteral("Nova aba 2"));
        QVERIFY(groups->find(first)->color != groups->find(second)->color);
        QCOMPARE(inserted.size(), 2);
        QCOMPARE(reset.size(), 0);
    }

    // Bug: uma chave que algum input ainda tinha (aba apagada por um caminho que não limpou
    // os inputs) era reaproveitada, e o input aparecia sozinho na aba nova.
    void newTabNeverReusesAKeyStillOnAnInput()
    {
        Input camera = *inputs->find(2);
        camera.groups.append(QStringLiteral("aba-1"));
        QVERIFY(inputs->replace(camera));

        const QString key = controller->create();

        QVERIFY(key != QStringLiteral("aba-1"));
        QCOMPARE(inputs->countInGroup(key), 0);
    }

    void optionsNotifyOnEveryChange()
    {
        QSignalSpy changed(groups, &GroupModel::groupsChanged);
        const QString key = controller->create();
        controller->rename(key, QStringLiteral("Ceia"));
        controller->setColor(key, QColor(0xB9, 0x1C, 0x1C)); // a aba nova nasce azul
        controller->move(key, -1);
        controller->remove(key);
        groups->setGroups({});
        QCOMPARE(changed.size(), 6);
    }

    void renameTrimsAndRefusesEmpty()
    {
        QVERIFY(controller->rename(QStringLiteral("louvor"), QStringLiteral("  Louvor   da  manhã ")));
        QCOMPARE(groups->find(QStringLiteral("louvor"))->label, QStringLiteral("Louvor da manhã"));

        QVERIFY(!controller->rename(QStringLiteral("louvor"), QStringLiteral("   ")));
        QCOMPARE(groups->find(QStringLiteral("louvor"))->label, QStringLiteral("Louvor da manhã"));
        QVERIFY(!controller->rename(QStringLiteral("nao-existe"), QStringLiteral("X")));
    }

    void renameAndColorChangeOnlyThatRow()
    {
        QSignalSpy changed(groups, &QAbstractItemModel::dataChanged);
        QVERIFY(controller->setColor(QStringLiteral("avisos"), QColor(0xBE, 0x18, 0x5D)));
        QCOMPARE(changed.size(), 1);
        const QModelIndex row = changed.first().at(0).value<QModelIndex>();
        QCOMPARE(row.row(), groups->rowOf(QStringLiteral("avisos")));
        QVERIFY(!controller->setColor(QStringLiteral("avisos"), QColor()));
    }

    void moveStaysInsideTheList()
    {
        QVERIFY(controller->move(QStringLiteral("palavra"), -1));
        QCOMPARE(keys(), (QStringList{QStringLiteral("cameras"), QStringLiteral("palavra"), QStringLiteral("louvor"),
                                      QStringLiteral("avisos")}));
        QVERIFY(!controller->move(QStringLiteral("cameras"), -1));
        QVERIFY(!controller->move(QStringLiteral("avisos"), +1));
        QVERIFY(controller->move(QStringLiteral("cameras"), +1));
        QCOMPARE(keys().first(), QStringLiteral("palavra"));
    }

    void removeTakesTheTabOutOfEveryInputButKeepsInputs()
    {
        const int before = inputs->count();
        QVERIFY(inputs->countInGroup(QStringLiteral("louvor")) > 0);
        QSignalSpy removed(controller, &GroupsController::removed);

        QVERIFY(controller->remove(QStringLiteral("louvor")));

        QCOMPARE(inputs->count(), before);
        QCOMPARE(inputs->countInGroup(QStringLiteral("louvor")), 0);
        QVERIFY(!groups->find(QStringLiteral("louvor")));
        QCOMPARE(removed.size(), 1);
        QCOMPARE(removed.first().first().toString(), QStringLiteral("louvor"));
        QVERIFY(!controller->remove(QStringLiteral("louvor")));
    }

    void membershipTogglesAndValidatesIds()
    {
        const int camera = 2; // Câmera Geral: só em "cameras"
        QVERIFY(!controller->isMember(QStringLiteral("avisos"), camera));
        QVERIFY(controller->setMember(QStringLiteral("avisos"), camera, true));
        QVERIFY(controller->isMember(QStringLiteral("avisos"), camera));
        QVERIFY(!controller->setMember(QStringLiteral("avisos"), camera, true)); // já está
        QCOMPARE(controller->colorsOf(camera).size(), 2);

        QVERIFY(controller->setMember(QStringLiteral("avisos"), camera, false));
        QVERIFY(!controller->isMember(QStringLiteral("avisos"), camera));
        QVERIFY(!controller->setMember(QStringLiteral("avisos"), 999, true));
        QVERIFY(!controller->setMember(QStringLiteral("nao-existe"), camera, true));
    }

    void colorsFollowTheTabOrder()
    {
        const int pulpit = 1; // em cameras e palavra
        QCOMPARE(controller->colorsOf(pulpit),
                 (QVariantList{groups->find(QStringLiteral("cameras"))->color,
                               groups->find(QStringLiteral("palavra"))->color}));
        controller->move(QStringLiteral("palavra"), -2);
        QCOMPARE(controller->colorsOf(pulpit).first().value<QColor>(), groups->find(QStringLiteral("palavra"))->color);
    }

    void countsFollowMembership()
    {
        const int row = groups->rowOf(QStringLiteral("avisos"));
        const int before = groups->data(groups->index(row), GroupModel::CountRole).toInt();
        controller->setMember(QStringLiteral("avisos"), 2, true);
        QCOMPARE(groups->data(groups->index(row), GroupModel::CountRole).toInt(), before + 1);
    }
};

QTEST_GUILESS_MAIN(TestGroupsController)
#include "tst_groupscontroller.moc"
