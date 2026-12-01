#include "CameraResolution.h"
#include "FrameFit.h"
#include "Input.h"

#include <QTest>

using namespace fourclip;

// Enquadramento (Ajustar, Preencher, Esticar, Tamanho original) e resolução da câmera guardados
// nas settings do input: padrões de preset antigo, ids desconhecidos e o que recria a fonte.
class TestFrameFit : public QObject
{
    Q_OBJECT

private:
    static Input inputOf(InputKind::Value kind, const QVariantMap &settings = {})
    {
        Input input;
        input.id = 1;
        input.kind = kind;
        input.settings = settings;
        return input;
    }

private slots:
    // A automática do Windows: a igual ao canvas; senão a maior abaixo; senão a menor acima.
    void closestResolutionToTheCanvas()
    {
        const QSize canvas(1920, 1080);
        const QString fullHd = QStringLiteral("1920x1080");
        const QString hd = QStringLiteral("1280x720");
        const QString uhd = QStringLiteral("3840x2160");
        QCOMPARE(CameraResolution::closestTo(canvas, {uhd, fullHd, hd}), fullHd);
        QCOMPARE(CameraResolution::closestTo(canvas, {uhd, hd, QStringLiteral("640x480")}), hd);
        QCOMPARE(CameraResolution::closestTo(canvas, {uhd}), uhd);
        QCOMPARE(CameraResolution::closestTo(canvas, {QStringLiteral("800x600")}), CameraResolution::automatic());
        QCOMPARE(CameraResolution::closestTo(canvas, {}), CameraResolution::automatic());
    }

    // Preset antigo (sem a chave): Ajustar, sem a margem de 8% de antes.
    void missingKeyIsFit() { QCOMPARE(FrameFits::of(inputOf(InputKind::Camera)), FrameFit::Fit); }

    // Preset de versão futura com um modo que esta não conhece: o padrão, sem erro.
    void unknownIdFallsBackToFit()
    {
        const QVariantMap settings{{FrameFits::key(), QStringLiteral("zoomed")}};
        QCOMPARE(FrameFits::of(inputOf(InputKind::Camera, settings)), FrameFit::Fit);
    }

    void roundTripIds()
    {
        for (FrameFit fit : {FrameFit::Fit, FrameFit::Fill, FrameFit::Stretch, FrameFit::Original})
            QCOMPARE(FrameFits::fromId(FrameFits::idOf(fit)), fit);
        QCOMPARE(FrameFits::idOf(FrameFit::Fill), QStringLiteral("fill"));
        QCOMPARE(FrameFits::idOf(FrameFit::Original), QStringLiteral("original"));
    }

    void appliesOnlyToVideoSources()
    {
        for (InputKind::Value kind : {InputKind::Camera, InputKind::Screen, InputKind::Video, InputKind::Stream})
            QVERIFY(FrameFits::appliesTo(kind));
        for (InputKind::Value kind : {InputKind::Image, InputKind::Slides, InputKind::Browser, InputKind::Plugin,
                 InputKind::Title, InputKind::List})
            QVERIFY(!FrameFits::appliesTo(kind));
    }

    void changedComparesTheMode()
    {
        const Input fit = inputOf(InputKind::Camera);
        const Input fill = inputOf(InputKind::Camera, {{FrameFits::key(), QStringLiteral("fill")}});
        const Input explicitFit = inputOf(InputKind::Camera, {{FrameFits::key(), QStringLiteral("fit")}});
        QVERIFY(FrameFits::changed(fit, fill));
        QVERIFY(!FrameFits::changed(fit, explicitFit)); // ausente e "fit" são o mesmo modo
        QVERIFY(!FrameFits::changed(inputOf(InputKind::Image), inputOf(InputKind::Image, fill.settings)));
    }

    void sourceSettingsDropFrameFit()
    {
        const QVariantMap settings{
            {FrameFits::key(), QStringLiteral("fill")}, {QStringLiteral("device"), QStringLiteral("cam-1")}};
        const QVariantMap source = FrameFits::sourceSettings(settings);
        QVERIFY(!source.contains(FrameFits::key()));
        QCOMPARE(source.value(QStringLiteral("device")).toString(), QStringLiteral("cam-1"));
        QCOMPARE(source.size(), 1);
    }

    void cameraResolutionUnknownIsAuto()
    {
        QCOMPARE(CameraResolution::of(inputOf(InputKind::Camera)), CameraResolution::automatic());
        const QVariantMap odd{{CameraResolution::key(), QStringLiteral("1919x1080")}};
        QCOMPARE(CameraResolution::of(inputOf(InputKind::Camera, odd)), CameraResolution::automatic());
        const QVariantMap hd{{CameraResolution::key(), QStringLiteral("1280x720")}};
        QCOMPARE(CameraResolution::of(inputOf(InputKind::Camera, hd)), QStringLiteral("1280x720"));
    }

    void cameraResolutionSize()
    {
        QCOMPARE(CameraResolution::size(QStringLiteral("1920x1080")), QSize(1920, 1080));
        QCOMPARE(CameraResolution::size(QStringLiteral("640x480")), QSize(640, 480));
        QCOMPARE(CameraResolution::size(CameraResolution::automatic()), QSize());
        QCOMPARE(CameraResolution::size(QStringLiteral("grande")), QSize());
    }

    // A câmera de outro computador que não aceita a resolução do preset fica na automática:
    // mandar o preset ao plugin deixaria a câmera preta.
    void unsupportedResolutionFallsBackToAuto()
    {
        const QStringList hdOnly{QStringLiteral("1920x1080")};
        QCOMPARE(CameraResolution::effective(QStringLiteral("3840x2160"), hdOnly), CameraResolution::automatic());
        QCOMPARE(CameraResolution::effective(QStringLiteral("1920x1080"), hdOnly), QStringLiteral("1920x1080"));
        QCOMPARE(CameraResolution::effective(QStringLiteral("1920x1080"), {}), CameraResolution::automatic());
        QCOMPARE(CameraResolution::effective(CameraResolution::automatic(), hdOnly), CameraResolution::automatic());
    }
};

QTEST_GUILESS_MAIN(TestFrameFit)
#include "tst_framefit.moc"
