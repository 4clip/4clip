#include "DisplayStyle.h"

#include <QTest>

using namespace fourclip::biblia;

class StyleTest : public QObject
{
    Q_OBJECT

private slots:
    void defaultsAreTheMockups()
    {
        const DisplayStyle style;
        QCOMPARE(style.model, DisplayStyle::Model::LowerThird);
        QCOMPARE(style.reference, DisplayStyle::ReferencePlace::Top);
        QVERIFY(style.split);
        QVERIFY(style.oneVerse);
        QVERIFY(!style.showVersion);
        QCOMPARE(DisplayStyle::fromMap({}), style);
    }

    void mapKeys()
    {
        const QVariantMap map = DisplayStyle().toMap();
        QCOMPARE(map.value(QStringLiteral("model")).toString(), QStringLiteral("lower"));
        QCOMPARE(map.value(QStringLiteral("reference")).toString(), QStringLiteral("top"));
        QCOMPARE(map.value(QStringLiteral("split")).toBool(), true);
        QCOMPARE(map.value(QStringLiteral("oneVerse")).toBool(), true);
        QCOMPARE(map.value(QStringLiteral("showVersion")).toBool(), false);
    }

    void roundTrip()
    {
        for (const auto model : {DisplayStyle::Model::Fullscreen, DisplayStyle::Model::LowerThird,
                 DisplayStyle::Model::OverCamera}) {
            DisplayStyle style;
            style.model = model;
            style.reference = DisplayStyle::ReferencePlace::Bottom;
            style.split = false;
            style.oneVerse = false;
            style.showVersion = true;
            QCOMPARE(DisplayStyle::fromMap(style.toMap()), style);
        }
        QCOMPARE(DisplayStyle::fromMap({{QStringLiteral("model"), QStringLiteral("full")}}).model,
            DisplayStyle::Model::Fullscreen);
        QCOMPARE(DisplayStyle::fromMap({{QStringLiteral("model"), QStringLiteral("camera")}}).model,
            DisplayStyle::Model::OverCamera);
    }

    void unknownValuesFallBackToDefaults()
    {
        const QVariantMap map{
            {QStringLiteral("model"), QStringLiteral("hologram")},
            {QStringLiteral("reference"), 7},
            {QStringLiteral("split"), QStringLiteral("talvez")},
            {QStringLiteral("oneVerse"), QVariant()},
        };
        QCOMPARE(DisplayStyle::fromMap(map), DisplayStyle());
    }
};

QTEST_GUILESS_MAIN(StyleTest)
#include "tst_bb_style.moc"
