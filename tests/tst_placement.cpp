#include "Placement.h"

#include <QTest>

#include <cmath>

using namespace fourclip;

// Posições prontas das abas Posição e Camadas.
class TestPlacement : public QObject
{
    Q_OBJECT

private slots:
    void presetsKeepOrderAndKeys()
    {
        const QList<PlacementPreset> presets = PlacementPresets::all();
        QStringList keys;
        for (const PlacementPreset &preset : presets)
            keys.append(preset.key);
        QCOMPARE(keys, (QStringList{QStringLiteral("fullscreen"), QStringLiteral("pipTopRight"),
                                    QStringLiteral("pipTopLeft"), QStringLiteral("pipBottomRight"),
                                    QStringLiteral("pipBottomLeft"), QStringLiteral("halfLeft"),
                                    QStringLiteral("halfRight")}));
    }

    void fullscreenIsIdentity()
    {
        QVERIFY(PlacementPresets::byKey(QStringLiteral("fullscreen")).isIdentity());
    }

    void pipSitsInTopRightCorner()
    {
        const Placement pip = PlacementPresets::byKey(QStringLiteral("pipTopRight"));
        QCOMPARE(pip.zoom, 0.3);
        QCOMPARE(pip.panX, 0.62);
        QCOMPARE(pip.panY, 0.62);
        QCOMPARE(pip.rotation, 0.0);
        QCOMPARE(pip.crop, Crop());
        // O PiP inteiro cabe no quadro: centro + metade do tamanho não passa da borda.
        QVERIFY(pip.panX + pip.zoom <= 1.0);
        QVERIFY(pip.panY + pip.zoom <= 1.0);
    }

    void halfLeftFillsLeftHalf()
    {
        const Placement half = PlacementPresets::byKey(QStringLiteral("halfLeft"));
        QCOMPARE(half.zoom, 0.5);
        QCOMPARE(half.panX, -0.5);
        QCOMPARE(half.panY, 0.0);
        // Borda esquerda do item encosta na do quadro (-1) e a direita no centro (0).
        QCOMPARE(half.panX - half.zoom, -1.0);
        QCOMPARE(half.panX + half.zoom, 0.0);
    }

    void everyPipFitsInsideTheFrame()
    {
        for (const PlacementPreset &preset : PlacementPresets::all()) {
            const Placement &p = preset.placement;
            QVERIFY2(std::abs(p.panX) + p.zoom <= 1.0, qPrintable(preset.key));
            QVERIFY2(std::abs(p.panY) + p.zoom <= 1.0, qPrintable(preset.key));
        }
    }

    void unknownKeyFallsBackToIdentity()
    {
        QVERIFY(PlacementPresets::byKey(QStringLiteral("nope")).isIdentity());
    }

    void presetsSurviveMapRoundTrip()
    {
        for (const PlacementPreset &preset : PlacementPresets::all())
            QCOMPARE(Placement::fromMap(preset.placement.toMap()), preset.placement);
    }
};

QTEST_GUILESS_MAIN(TestPlacement)
#include "tst_placement.moc"
