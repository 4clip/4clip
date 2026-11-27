#include "PanelMessage.h"

#include <QJsonObject>
#include <QTest>

using namespace fourclip::plugincommon;

// A mensagem `state` do panel.html: os mesmos campos e regras do desenho em QPainter
// (lower third transparente, cor do refrão, referência, fundo só quando a configuração usa).
class TestPanelMessage : public QObject
{
    Q_OBJECT

private:
    static Slide verse(const QString &text, bool chorus = false)
    {
        Slide slide;
        slide.text = text;
        slide.chorus = chorus;
        return slide;
    }

private slots:
    void fullscreenWithoutAppearance()
    {
        PresentationSetting setting;
        RenderOptions options;
        options.reference = QStringLiteral("Hino 15");
        const QJsonObject message = PanelMessage::state(setting, verse(QStringLiteral("a1\na2")), options, {});
        QCOMPARE(message.value(QStringLiteral("type")).toString(), QStringLiteral("state"));
        QCOMPARE(message.value(QStringLiteral("text")).toString(), QStringLiteral("a1\na2"));
        QCOMPARE(message.value(QStringLiteral("reference")).toString(), QStringLiteral("Hino 15"));
        QCOMPARE(message.value(QStringLiteral("style")).toString(), QStringLiteral("full"));
        QCOMPARE(message.value(QStringLiteral("background")).toString(), QStringLiteral("#142921"));
        QCOMPARE(message.value(QStringLiteral("color")).toString(), QStringLiteral("#ffffff"));
        QCOMPARE(message.value(QStringLiteral("fontSize")).toInt(), 64);
        QVERIFY(!message.value(QStringLiteral("hidden")).toBool());
        QVERIFY(!message.contains(QStringLiteral("appearance")));
        options.transparentBackground = true; // o panel.html deixa o fundo vazado
        QCOMPARE(PanelMessage::state(setting, verse(QStringLiteral("a1")), options, {}).value(QStringLiteral("background")).toString(),
                 QStringLiteral("transparent"));
    }

    void chorusLowerThirdAndHidden()
    {
        PresentationSetting setting;
        setting.style = PresentationSetting::Style::LowerThird;
        const QJsonObject chorus = PanelMessage::state(setting, verse(QStringLiteral("c1"), true), {}, {});
        QCOMPARE(chorus.value(QStringLiteral("style")).toString(), QStringLiteral("lower-third"));
        QCOMPARE(chorus.value(QStringLiteral("color")).toString(), setting.chorusColor.name());

        RenderOptions hidden;
        hidden.hidden = true;
        const QJsonObject stopped = PanelMessage::state(setting, verse(QStringLiteral("c1")), hidden, {});
        QVERIFY(stopped.value(QStringLiteral("hidden")).toBool());
        QVERIFY(stopped.value(QStringLiteral("text")).toString().isEmpty());

        Slide end;
        end.end = true;
        QVERIFY(PanelMessage::state(setting, end, {}, {}).value(QStringLiteral("hidden")).toBool());
    }

    // Parado: só a letra e a referência somem; o fundo da configuração (cor e imagem) continua.
    void hiddenKeepsBackgroundAndImage()
    {
        PresentationSetting setting;
        setting.hasAppearance = true;
        setting.appearance.backgroundColor = QColor(0x33, 0x66, 0x99);
        setting.appearance.backgroundImage = true;
        setting.hasBackgroundImage = true;
        setting.backgroundImageFile = QStringLiteral("/cache/fundo.jpg");
        const QString path = QStringLiteral("/storage/fundo-1.jpg");
        RenderOptions options;
        options.hidden = true;
        options.reference = QStringLiteral("Hino 15");

        const QJsonObject message = PanelMessage::state(setting, verse(QStringLiteral("a1\na2")), options, path);
        QVERIFY(message.value(QStringLiteral("hidden")).toBool());
        QVERIFY(message.value(QStringLiteral("text")).toString().isEmpty());
        QVERIFY(message.value(QStringLiteral("reference")).toString().isEmpty());
        QCOMPARE(message.value(QStringLiteral("background")).toString(), QStringLiteral("#336699"));
        QCOMPARE(message.value(QStringLiteral("backgroundImage")).toString(), path);
        QCOMPARE(message.value(QStringLiteral("style")).toString(), QStringLiteral("full"));
    }

    void appearanceAndBackgroundImage()
    {
        PresentationSetting setting;
        setting.hasBackgroundImage = true;
        setting.backgroundImageFile = QStringLiteral("/cache/fundo.jpg");
        const QString path = QStringLiteral("/storage/fundo-1.jpg");
        QCOMPARE(PanelMessage::state(setting, verse(QStringLiteral("a")), {}, path).value(QStringLiteral("backgroundImage")).toString(),
                 path);

        setting.hasAppearance = true; // com appearance, só se o tipo de fundo for imagem
        setting.appearance.boxEnabled = true;
        setting.appearance.textAlign = Appearance::Align::Left;
        setting.appearance.boxPosition = Appearance::Position::Bottom;
        const QJsonObject message = PanelMessage::state(setting, verse(QStringLiteral("a")), {}, path);
        QVERIFY(message.value(QStringLiteral("backgroundImage")).toString().isEmpty());
        const QJsonObject appearance = message.value(QStringLiteral("appearance")).toObject();
        QVERIFY(appearance.value(QStringLiteral("boxEnabled")).toBool());
        QCOMPARE(appearance.value(QStringLiteral("textAlign")).toString(), QStringLiteral("left"));
        QCOMPARE(appearance.value(QStringLiteral("boxPosition")).toString(), QStringLiteral("bottom"));

        setting.appearance.backgroundImage = true;
        QCOMPARE(PanelMessage::state(setting, verse(QStringLiteral("a")), {}, path).value(QStringLiteral("backgroundImage")).toString(),
                 path);
    }
};

QTEST_MAIN(TestPanelMessage)
#include "tst_pc_panelmessage.moc"
