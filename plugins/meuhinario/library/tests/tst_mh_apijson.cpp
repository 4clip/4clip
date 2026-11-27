#include "ApiJson.h"
#include "ApiSamples.h"

#include <QJsonDocument>
#include <QTest>

using namespace fourclip::meuhinario;

class TestApiJson : public QObject
{
    Q_OBJECT

private slots:
    void hymnalMarksPersonalByUserId()
    {
        QJsonObject json = samples::hymnalJson(3, QStringLiteral("Meus hinos"), 12);
        QVERIFY(!ApiJson::hymnalFromJson(json).personal);
        json.insert(QStringLiteral("user_id"), 42);
        const Hymnal hymnal = ApiJson::hymnalFromJson(json);
        QCOMPARE(hymnal.id, 3);
        QCOMPARE(hymnal.hymnCount, 12);
        QVERIFY(hymnal.personal);
        QCOMPARE(ApiJson::hymnalFromJson(ApiJson::toJson(hymnal)), hymnal);
    }

    void hymnReadsLaravelFields()
    {
        QJsonObject json = samples::hymnJson(10, 15, 2, QStringLiteral("Grandioso és Tu"));
        json.insert(QStringLiteral("is_favorite"), true);
        const Hymn hymn = ApiJson::hymnFromJson(json);
        QCOMPARE(hymn.id, 10);
        QCOMPARE(hymn.number, 15);
        QCOMPARE(hymn.position, 0); // position null
        QCOMPARE(hymn.hymnalId, 2);
        QCOMPARE(hymn.hymnalName, QStringLiteral("Harpa"));
        QVERIFY(hymn.favorite);
        QCOMPARE(hymn.updatedAt, QDateTime(QDate(2026, 1, 10), QTime(12, 0), QTimeZone::UTC));
    }

    void hymnAcceptsNumberAsText()
    {
        QJsonObject json = samples::hymnJson(1, 0, 1, QStringLiteral("A"));
        json.insert(QStringLiteral("number"), QStringLiteral("27"));
        json.insert(QStringLiteral("position"), 4);
        const Hymn hymn = ApiJson::hymnFromJson(json);
        QCOMPARE(hymn.number, 27);
        QCOMPARE(hymn.position, 4);
    }

    void hymnRoundTrip()
    {
        Hymn hymn = ApiJson::hymnFromJson(samples::hymnJson(7, 8, 9, QStringLiteral("Ó, graça")));
        hymn.position = 3;
        hymn.personal = true;
        QCOMPARE(ApiJson::hymnFromJson(ApiJson::toJson(hymn)), hymn);
    }

    void listDropsItemsWithoutId()
    {
        const QJsonArray array{samples::hymnJson(1, 1, 1, QStringLiteral("A")), QJsonObject(), QStringLiteral("x"),
            samples::hymnJson(2, 2, 1, QStringLiteral("B"))};
        QCOMPARE(ApiJson::listFromJson<Hymn>(array, ApiJson::hymnFromJson).size(), 2);
    }

    void settingWithoutAppearanceUsesStyleDefaults()
    {
        QJsonObject json = samples::settingJson(5, true);
        json.insert(QStringLiteral("theme_font"), QStringLiteral("bottom_page"));
        const PresentationSetting setting = ApiJson::settingFromJson(json);
        QCOMPARE(setting.style, PresentationSetting::Style::LowerThird);
        QVERIFY(!setting.hasAppearance);
        QVERIFY(setting.hasBackgroundImage);
        QCOMPARE(setting.fontSize, 80);
        QCOMPARE(setting.appearance, ApiJson::defaultAppearance(PresentationSetting::Style::LowerThird));
        QVERIFY(setting.appearance.boxEnabled);
        QCOMPARE(setting.appearance.boxWidth, 92);
        QCOMPARE(setting.appearance.boxPosition, Appearance::Position::Bottom);
    }

    void settingReadsAppearance()
    {
        QJsonObject json = samples::settingJson(1, false);
        json.insert(QStringLiteral("lyric_color"), QStringLiteral("#112233"));
        json.insert(QStringLiteral("appearance"), QJsonObject{
            {QStringLiteral("backgroundColor"), QStringLiteral("#000000")},
            {QStringLiteral("backgroundFit"), QStringLiteral("contain")},
            {QStringLiteral("backgroundPosition"), QStringLiteral("top")},
            {QStringLiteral("backgroundType"), QStringLiteral("image")},
            {QStringLiteral("boxEnabled"), true},
            {QStringLiteral("boxOpacity"), 40},
            {QStringLiteral("boxWidth"), 60},
            {QStringLiteral("boxPosition"), QStringLiteral("bottom")},
            {QStringLiteral("borderWidth"), 4},
            {QStringLiteral("textAlign"), QStringLiteral("left")},
            {QStringLiteral("textShadow"), true},
        });
        const PresentationSetting setting = ApiJson::settingFromJson(json);
        QCOMPARE(setting.lyricColor, QColor(0x11, 0x22, 0x33));
        QVERIFY(setting.hasAppearance);
        const Appearance &a = setting.appearance;
        QCOMPARE(a.backgroundColor, QColor(Qt::black));
        QVERIFY(a.backgroundContain);
        QVERIFY(a.backgroundImage);
        QCOMPARE(a.backgroundPosition, Appearance::Position::Top);
        QVERIFY(a.boxEnabled);
        QCOMPARE(a.boxOpacity, 40);
        QCOMPARE(a.boxWidth, 60);
        QCOMPARE(a.boxPosition, Appearance::Position::Bottom);
        QCOMPARE(a.borderWidth, 4);
        QCOMPARE(a.textAlign, Appearance::Align::Left);
        QVERIFY(a.textShadow);
        QCOMPARE(a.boxPadding, Appearance().boxPadding); // ausente: padrão
    }

    // O font_size da conta está na escala do editor do Meu Hinário (450 = 64 px em 1920), como o
    // Presenter.vue converte: "Letra pequena" (563) não pode sair no teto de 120 px.
    void fontSizeIsConvertedToPixels_data()
    {
        QTest::addColumn<int>("fontSize");
        QTest::addColumn<int>("pixels");
        QTest::newRow("padrão") << 450 << 64;
        QTest::newRow("letra pequena") << 563 << 80;
        QTest::newRow("letra grande") << 800 << 114;
        QTest::newRow("teto") << 2000 << 120;
        QTest::newRow("piso") << 24 << 24;
    }

    void fontSizeIsConvertedToPixels()
    {
        QFETCH(int, fontSize);
        QFETCH(int, pixels);
        QJsonObject json = samples::settingJson(1, false);
        json.insert(QStringLiteral("font_size"), fontSize);
        const PresentationSetting setting = ApiJson::settingFromJson(json);
        QCOMPARE(setting.fontSize, pixels);
        QCOMPARE(ApiJson::settingFromJson(ApiJson::toJson(setting)).fontSize, pixels); // cache
    }

    void outOfRangeValuesFallBackToDefaults()
    {
        QJsonObject json = samples::settingJson(1, false);
        json.insert(QStringLiteral("font_size"), 5);
        json.insert(QStringLiteral("lines_per_slide"), 12);
        json.insert(QStringLiteral("lyric_color"), QStringLiteral("red"));
        json.insert(QStringLiteral("chorus_lyric_color"), QStringLiteral("#12345"));
        json.insert(QStringLiteral("appearance"), QJsonObject{
            {QStringLiteral("boxOpacity"), 150},
            {QStringLiteral("boxWidth"), 10},
            {QStringLiteral("borderRadius"), -1},
            {QStringLiteral("boxPosition"), QStringLiteral("left")},
            {QStringLiteral("boxColor"), QStringLiteral("rgb(0,0,0)")},
        });
        const PresentationSetting setting = ApiJson::settingFromJson(json);
        const PresentationSetting defaults;
        QCOMPARE(setting.fontSize, defaults.fontSize);
        QCOMPARE(setting.linesPerSlide, defaults.linesPerSlide);
        QCOMPARE(setting.lyricColor, defaults.lyricColor);
        QCOMPARE(setting.chorusColor, defaults.chorusColor);
        QCOMPARE(setting.appearance, Appearance());
    }

    void settingRoundTrip()
    {
        QJsonObject json = samples::settingJson(9, true);
        json.insert(QStringLiteral("appearance"), QJsonObject{{QStringLiteral("boxEnabled"), true},
            {QStringLiteral("borderColor"), QStringLiteral("#abcdef")}});
        json.insert(QStringLiteral("theme_font"), QStringLiteral("bottom_page"));
        const PresentationSetting setting = ApiJson::settingFromJson(json);
        QCOMPARE(ApiJson::settingFromJson(ApiJson::toJson(setting)), setting);
        const PresentationSetting plain = ApiJson::settingFromJson(samples::settingJson(2, false));
        QCOMPARE(ApiJson::settingFromJson(ApiJson::toJson(plain)), plain);
    }

    void packageRoundTrip()
    {
        const QJsonArray hymns{samples::hymnJson(1, 1, 4, QStringLiteral("A")), samples::hymnJson(2, 2, 4, QStringLiteral("B"))};
        const QJsonObject data = samples::packageJson(4, hymns, QStringLiteral("abc")).value(QStringLiteral("data")).toObject();
        const HymnalPackage package = ApiJson::packageFromJson(data);
        QCOMPARE(package.hymnal.id, 4);
        QCOMPARE(package.hymns.size(), 2);
        QCOMPARE(package.hymnal.hymnCount, 2);
        QCOMPARE(package.checksum, QStringLiteral("abc"));
        QVERIFY(package.updatedAt.isValid());
        QCOMPARE(ApiJson::packageFromJson(ApiJson::toJson(package)), package);
    }

    void hymnPageReadsPagination()
    {
        const QJsonObject json{{QStringLiteral("data"), QJsonArray{samples::hymnJson(1, 1, 1, QStringLiteral("A"))}},
            {QStringLiteral("current_page"), 2}, {QStringLiteral("last_page"), 5}};
        const HymnPage page = ApiJson::hymnPageFromJson(json);
        QCOMPARE(page.hymns.size(), 1);
        QCOMPARE(page.currentPage, 2);
        QCOMPARE(page.lastPage, 5);
    }

    void deviceResponses()
    {
        const DeviceCode code = ApiJson::deviceCodeFromJson({{QStringLiteral("device_code"), QStringLiteral("dc")},
            {QStringLiteral("user_code"), QStringLiteral("ABCD-EFGH")},
            {QStringLiteral("verification_uri"), QStringLiteral("https://meuhinario.com.br/dispositivo")},
            {QStringLiteral("expires_in"), 600}, {QStringLiteral("interval"), 5}});
        QCOMPARE(code.userCode, QStringLiteral("ABCD-EFGH"));
        QCOMPARE(code.expiresInSeconds, 600);
        QCOMPARE(code.intervalSeconds, 5);

        const DeviceGrant grant = ApiJson::deviceGrantFromJson({{QStringLiteral("token"), QStringLiteral("1|abc")},
            {QStringLiteral("expires_at"), QStringLiteral("2027-02-15T10:00:00.000000Z")},
            {QStringLiteral("user"), QJsonObject{{QStringLiteral("id"), 8}, {QStringLiteral("name"), QStringLiteral("Ana")},
                                         {QStringLiteral("email"), QStringLiteral("ana@example.com")}}}});
        QCOMPARE(grant.token, QStringLiteral("1|abc"));
        QCOMPARE(grant.user.id, 8);
        QCOMPARE(grant.expiresAt.date(), QDate(2027, 2, 15));
    }

    void datesKeepMilliseconds()
    {
        const QDateTime date = ApiJson::dateFromJson(QStringLiteral("2026-05-01T10:20:30.123456Z"));
        QCOMPARE(date.time().msec(), 123);
        QCOMPARE(ApiJson::dateFromJson(ApiJson::dateToJson(date)), date);
        QVERIFY(!ApiJson::dateFromJson(QStringLiteral("ontem")).isValid());
    }
};

QTEST_GUILESS_MAIN(TestApiJson)
#include "tst_mh_apijson.moc"
