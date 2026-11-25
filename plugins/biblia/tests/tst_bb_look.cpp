#include "PanelLook.h"
#include "PanelMessage.h"
#include "SlideRenderer.h"

#include <QImage>
#include <QJsonObject>
#include <QTest>

using namespace fourclip::biblia;
using namespace fourclip::plugincommon;

namespace {

DisplayStyle styleWith(DisplayStyle::Model model)
{
    DisplayStyle style;
    style.model = model;
    return style;
}

QImage render(DisplayStyle::Model model)
{
    SlideRenderer renderer;
    Slide slide;
    slide.text = QStringLiteral("Salmos 23:1\n\n1 [Texto 1]");
    return renderer.render(PanelLook::settingFor(styleWith(model)), slide, RenderOptions());
}

} // namespace

// O visual de cada modelo do "EXIBIÇÃO" no desenho em QPainter (transparência) e na mensagem do
// panel.html (style e appearance).
class LookTest : public QObject
{
    Q_OBJECT

private slots:
    void cornersAreTransparentOnlyOverOtherSources()
    {
        QCOMPARE(qAlpha(render(DisplayStyle::Model::Fullscreen).pixel(0, 0)), 255);
        QCOMPARE(qAlpha(render(DisplayStyle::Model::LowerThird).pixel(0, 0)), 0);
        QCOMPARE(qAlpha(render(DisplayStyle::Model::OverCamera).pixel(0, 0)), 0);
        const QImage camera = render(DisplayStyle::Model::OverCamera);
        QCOMPARE(qAlpha(camera.pixel(camera.width() - 1, camera.height() - 1)), 0);
    }

    void panelMessageCarriesStyleAndAppearance()
    {
        Slide slide;
        slide.text = QStringLiteral("1 [Texto 1]");
        const auto message = [&slide](DisplayStyle::Model model) {
            return PanelMessage::state(PanelLook::settingFor(styleWith(model)), slide, RenderOptions(), QString());
        };
        const QJsonObject full = message(DisplayStyle::Model::Fullscreen);
        QCOMPARE(full.value(QStringLiteral("style")).toString(), QStringLiteral("full"));
        QVERIFY(!full.contains(QStringLiteral("appearance")));
        QCOMPARE(full.value(QStringLiteral("fontSize")).toInt(), PanelLook::FontSize);
        QCOMPARE(full.value(QStringLiteral("color")).toString(), QStringLiteral("#ffffff"));

        const QJsonObject lower = message(DisplayStyle::Model::LowerThird);
        QCOMPARE(lower.value(QStringLiteral("style")).toString(), QStringLiteral("lower-third"));
        QVERIFY(!lower.contains(QStringLiteral("appearance")));

        const QJsonObject camera = message(DisplayStyle::Model::OverCamera);
        QCOMPARE(camera.value(QStringLiteral("style")).toString(), QStringLiteral("lower-third"));
        const QJsonObject appearance = camera.value(QStringLiteral("appearance")).toObject();
        QCOMPARE(appearance.value(QStringLiteral("boxEnabled")).toBool(), false);
        QCOMPARE(appearance.value(QStringLiteral("boxPosition")).toString(), QStringLiteral("center"));
        QCOMPARE(appearance.value(QStringLiteral("textShadow")).toBool(), true);
    }
};

QTEST_MAIN(LookTest)
#include "tst_bb_look.moc"
