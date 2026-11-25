#include "CurrentTabController.h"
#include "GroupModel.h"
#include "GroupsController.h"
#include "InputModel.h"
#include "SmartTabModel.h"
#include "SmartTabs.h"

#include <QSignalSpy>
#include <QTest>

#include <memory>

using namespace fourclip;

// A aba aberta na grade (App.currentGroup): a aba que deixa de existir leva a grade para "Todos".
class TestCurrentTab : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<InputModel> inputs;
    std::unique_ptr<GroupModel> groups;
    std::unique_ptr<GroupsController> library;
    std::unique_ptr<SmartTabModel> smartTabs;
    std::unique_ptr<CurrentTabController> tab;

    static Input input(InputId id, InputKind::Value kind)
    {
        Input result;
        result.id = id;
        result.kind = kind;
        result.name = QStringLiteral("Input %1").arg(id);
        return result;
    }

    static QString cameras() { return SmartTabs::keyOf(SmartTabs::Category::Cameras); }

private slots:
    void init()
    {
        inputs = std::make_unique<InputModel>();
        inputs->setInputs({input(1, InputKind::Camera), input(2, InputKind::Video)});
        groups = std::make_unique<GroupModel>(inputs.get());
        library = std::make_unique<GroupsController>(groups.get(), inputs.get());
        smartTabs = std::make_unique<SmartTabModel>(inputs.get());
        smartTabs->setEnabled(true);
        tab = std::make_unique<CurrentTabController>(library.get(), smartTabs.get());
    }

    void cleanup()
    {
        tab.reset();
        smartTabs.reset();
        library.reset();
        groups.reset();
        inputs.reset();
    }

    void setKeyNotifiesOnlyOnChange()
    {
        QSignalSpy changed(tab.get(), &CurrentTabController::changed);
        tab->setKey(cameras());
        tab->setKey(cameras());
        QCOMPARE(changed.count(), 1);
        QCOMPARE(tab->key(), cameras());
        QVERIFY(tab->userGroupKey().isEmpty()); // aba inteligente não é aba do operador
    }

    void removedUserTabGoesBackToAll()
    {
        const QString key = library->create();
        tab->setKey(key);
        QCOMPARE(tab->userGroupKey(), key);
        QVERIFY(library->remove(key));
        QVERIFY(tab->key().isEmpty());
    }

    // Aba "Câmeras" aberta e o último input do tipo apagado: a grade volta para "Todos".
    void lastInputOfTheSmartTabGoesBackToAll()
    {
        tab->setKey(cameras());
        inputs->remove(1);
        QVERIFY(!smartTabs->contains(cameras()));
        QVERIFY(tab->key().isEmpty());
    }

    void turningSmartTabsOffGoesBackToAll()
    {
        tab->setKey(cameras());
        smartTabs->setEnabled(false);
        QVERIFY(tab->key().isEmpty());
    }

    void otherTabsChangingKeepTheOpenOne()
    {
        tab->setKey(cameras());
        inputs->remove(2); // a aba de mídia some, a de câmeras continua
        QCOMPARE(tab->key(), cameras());
    }
};

QTEST_GUILESS_MAIN(TestCurrentTab)
#include "tst_currenttab.moc"
