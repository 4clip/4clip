#include "InputFilterModel.h"
#include "InputModel.h"
#include "SmartTabModel.h"
#include "SmartTabs.h"

#include <QSignalSpy>
#include <QTest>

using namespace fourclip;

// Abas inteligentes: categoria de cada tipo, quais abas aparecem (só as com inputs, depois de
// ligar), contagens, filtro da grade e os sinais exatos do modelo.
class TestSmartTabs : public QObject
{
    Q_OBJECT

private:
    InputModel *inputs = nullptr;
    SmartTabModel *tabs = nullptr;

    static Input input(InputId id, InputKind::Value kind)
    {
        Input result;
        result.id = id;
        result.kind = kind;
        result.name = QStringLiteral("Input %1").arg(id);
        return result;
    }

    QStringList keys() const
    {
        QStringList result;
        for (int row = 0; row < tabs->rowCount(); ++row)
            result.append(tabs->data(tabs->index(row), SmartTabModel::KeyRole).toString());
        return result;
    }

    int countAt(int row) const { return tabs->data(tabs->index(row), SmartTabModel::CountRole).toInt(); }

    static QString cameras() { return SmartTabs::keyOf(SmartTabs::Category::Cameras); }
    static QString media() { return SmartTabs::keyOf(SmartTabs::Category::Media); }
    static QString church() { return SmartTabs::keyOf(SmartTabs::Category::Church); }

private slots:
    void init()
    {
        inputs = new InputModel(this);
        inputs->setInputs({input(1, InputKind::Camera), input(2, InputKind::Camera), input(3, InputKind::Video)});
        tabs = new SmartTabModel(inputs, this);
    }

    void cleanup()
    {
        delete tabs;
        delete inputs;
    }

    void everyKindHasACategory()
    {
        QCOMPARE(SmartTabs::categoryOf(InputKind::Stream), SmartTabs::Category::Cameras);
        QCOMPARE(SmartTabs::categoryOf(InputKind::Screen), SmartTabs::Category::Cameras);
        QCOMPARE(SmartTabs::categoryOf(InputKind::List), SmartTabs::Category::Media);
        QCOMPARE(SmartTabs::categoryOf(InputKind::Image), SmartTabs::Category::Media);
        QCOMPARE(SmartTabs::categoryOf(InputKind::Slides), SmartTabs::Category::Church);
        QCOMPARE(SmartTabs::categoryOf(InputKind::Plugin), SmartTabs::Category::Church);
    }

    void keysAreRecognized()
    {
        QCOMPARE(cameras(), QStringLiteral("smart:cameras"));
        QVERIFY(SmartTabs::isSmartKey(media()));
        QVERIFY(!SmartTabs::isSmartKey(QStringLiteral("aba-1")));
        QVERIFY(!SmartTabs::isSmartKey(QString()));
        QVERIFY(SmartTabs::matches(cameras(), InputKind::Camera));
        QVERIFY(!SmartTabs::matches(cameras(), InputKind::Video));
        QVERIFY(!SmartTabs::matches(QStringLiteral("aba-1"), InputKind::Camera));
    }

    void offByDefault()
    {
        QVERIFY(!tabs->enabled());
        QCOMPARE(tabs->rowCount(), 0);
    }

    void enablingShowsOnlyCategoriesWithInputs()
    {
        QSignalSpy inserted(tabs, &QAbstractItemModel::rowsInserted);
        QSignalSpy reset(tabs, &QAbstractItemModel::modelReset);
        QSignalSpy changed(tabs, &SmartTabModel::tabsChanged);
        tabs->setEnabled(true);
        QCOMPARE(keys(), (QStringList{cameras(), media()}));
        QCOMPARE(countAt(0), 2);
        QCOMPARE(countAt(1), 1);
        QCOMPARE(inserted.count(), 2);
        QCOMPARE(reset.count(), 0);
        QCOMPARE(changed.count(), 1);
        QCOMPARE(tabs->data(tabs->index(0), SmartTabModel::LabelRole).toString(), QStringLiteral("Câmeras"));
        QVERIFY(tabs->data(tabs->index(0), SmartTabModel::ColorRole).value<QColor>().isValid());
    }

    void newKindInsertsItsTabInOrder()
    {
        tabs->setEnabled(true);
        inputs->append(input(4, InputKind::Title));
        QCOMPARE(keys(), (QStringList{cameras(), media(), church()}));
        inputs->remove(3);
        QCOMPARE(keys(), (QStringList{cameras(), church()}));
        QSignalSpy inserted(tabs, &QAbstractItemModel::rowsInserted);
        inputs->append(input(5, InputKind::Image));
        QCOMPARE(keys(), (QStringList{cameras(), media(), church()}));
        QCOMPARE(inserted.count(), 1);
        QCOMPARE(inserted.first().at(1).toInt(), 1); // entre Câmeras e Igreja
    }

    void countsFollowTheInputs()
    {
        tabs->setEnabled(true);
        QSignalSpy data(tabs, &QAbstractItemModel::dataChanged);
        QSignalSpy changed(tabs, &SmartTabModel::tabsChanged);
        inputs->append(input(6, InputKind::Camera));
        QCOMPARE(countAt(0), 3);
        QVERIFY(data.count() >= 1);
        QCOMPARE(data.last().at(2).value<QList<int>>(), QList<int>{SmartTabModel::CountRole});
        QCOMPARE(changed.count(), 0); // as mesmas abas
    }

    void disablingRemovesTheTabs()
    {
        tabs->setEnabled(true);
        QSignalSpy removed(tabs, &QAbstractItemModel::rowsRemoved);
        QSignalSpy enabled(tabs, &SmartTabModel::enabledChanged);
        tabs->setEnabled(false);
        tabs->setEnabled(false);
        QCOMPARE(tabs->rowCount(), 0);
        QCOMPARE(removed.count(), 2);
        QCOMPARE(enabled.count(), 1);
        QVERIFY(!tabs->contains(cameras()));
    }

    void containsAnswersForShownTabs()
    {
        tabs->setEnabled(true);
        QVERIFY(tabs->contains(cameras()));
        QVERIFY(!tabs->contains(church()));
    }

    void gridFilterUsesTheKind()
    {
        InputFilterModel filter;
        filter.setSourceModel(inputs);
        filter.setGroup(cameras());
        QCOMPARE(filter.rowCount(), 2);
        filter.setGroup(media());
        QCOMPARE(filter.rowCount(), 1);
        QCOMPARE(filter.data(filter.index(0, 0), InputModel::InputIdRole).toInt(), 3);
        filter.setGroup(church());
        QCOMPARE(filter.rowCount(), 0);
        filter.setGroup(QString());
        QCOMPARE(filter.rowCount(), 3);
    }
};

QTEST_MAIN(TestSmartTabs)
#include "tst_smarttabs.moc"
