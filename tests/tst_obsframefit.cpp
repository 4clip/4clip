#include "ObsEngine.h"
#include "ObsInputScenes.h"
#include "ObsSourceFactory.h"

#include <QStandardPaths>
#include <QTest>

#include <memory>

using namespace fourclip;

// Enquadramento da fonte de vídeo com a libobs de verdade (só no build com FOURCLIP_WITH_LIBOBS):
// o item da fonte na cena conteúdo do input. A câmera não roda aqui; o Vídeo usa a mesma camada
// (LayerFit::Frame). Sem a libobs iniciando nesta máquina, o teste é pulado.
class TestObsFrameFit : public QObject
{
    Q_OBJECT

private:
    static constexpr InputId VideoId = 1;
    static constexpr InputId EmptyId = 2;
    static constexpr float Tolerance = 0.01f;

    std::unique_ptr<ObsEngine> engine;
    std::unique_ptr<ObsSourceFactory> factory;
    std::unique_ptr<ObsInputScenes> scenes;
    const VideoFormat format{1920, 1080, 30.0};

    static Input videoInput(const QString &file)
    {
        Input input;
        input.id = file.isEmpty() ? EmptyId : VideoId;
        input.name = file.isEmpty() ? QStringLiteral("Sem arquivo") : QStringLiteral("Abertura");
        input.kind = InputKind::Video;
        if (!file.isEmpty())
            input.settings.insert(QStringLiteral("file"), file);
        return input;
    }

    // O item da fonte de vídeo (sem posse), pelo nome: o fundo preto se chama "<nome> · fundo".
    obs_sceneitem_t *videoItem() const { return obs_scene_find_source(scenes->contentScene(VideoId), "Abertura"); }

    static bool near(float a, float b) { return qAbs(a - b) < Tolerance; }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QString error;
        engine = ObsEngine::create(&error);
        if (!engine)
            QSKIP(qPrintable(QStringLiteral("libobs não iniciou: %1").arg(error)));
        factory = std::make_unique<ObsSourceFactory>();
        scenes = std::make_unique<ObsInputScenes>();
        scenes->add(videoInput(QStringLiteral(FOURCLIP_TEST_FIXTURES "/azul-com-som.mp4")), *factory, format);
        scenes->add(videoInput(QString()), *factory, format);
        QVERIFY(videoItem());
    }

    void cleanupTestCase()
    {
        scenes.reset(); // antes da libobs desligar
        factory.reset();
        engine.reset();
    }

    // Preset sem "frameFit": o quadro inteiro, sem a margem de 8% de antes (falhava: a caixa
    // tinha 1612,8×907,2 em 153,6/86,4).
    void videoFillsTheWholeFrameByDefault()
    {
        obs_sceneitem_t *item = videoItem();
        vec2 bounds;
        obs_sceneitem_get_bounds(item, &bounds);
        vec2 position;
        obs_sceneitem_get_pos(item, &position);
        QCOMPARE(obs_sceneitem_get_bounds_type(item), OBS_BOUNDS_SCALE_INNER);
        QVERIFY(near(bounds.x, 1920.0f) && near(bounds.y, 1080.0f));
        QVERIFY(near(position.x, 0.0f) && near(position.y, 0.0f));
        QVERIFY(!obs_sceneitem_get_bounds_crop(item));
    }

    void fillCropsToBounds()
    {
        scenes->setFrameFit(VideoId, FrameFit::Fill, format);
        obs_sceneitem_t *item = videoItem();
        QCOMPARE(obs_sceneitem_get_bounds_type(item), OBS_BOUNDS_SCALE_OUTER);
        QVERIFY(obs_sceneitem_get_bounds_crop(item));

        scenes->setFrameFit(VideoId, FrameFit::Fit, format);
        QCOMPARE(obs_sceneitem_get_bounds_type(item), OBS_BOUNDS_SCALE_INNER);
        QVERIFY(!obs_sceneitem_get_bounds_crop(item));
    }

    void stretchUsesTheWholeBox()
    {
        scenes->setFrameFit(VideoId, FrameFit::Stretch, format);
        QCOMPARE(obs_sceneitem_get_bounds_type(videoItem()), OBS_BOUNDS_STRETCH);
    }

    // Tamanho original no centro; voltar para Ajustar desfaz o alinhamento e a posição.
    void originalUsesNaturalSize()
    {
        scenes->setFrameFit(VideoId, FrameFit::Original, format);
        obs_sceneitem_t *item = videoItem();
        vec2 scale;
        obs_sceneitem_get_scale(item, &scale);
        vec2 position;
        obs_sceneitem_get_pos(item, &position);
        QCOMPARE(obs_sceneitem_get_bounds_type(item), OBS_BOUNDS_NONE);
        QCOMPARE(obs_sceneitem_get_alignment(item), uint32_t(OBS_ALIGN_CENTER));
        QVERIFY(near(scale.x, 1.0f) && near(scale.y, 1.0f));
        QVERIFY(near(position.x, 960.0f) && near(position.y, 540.0f));

        scenes->setFrameFit(VideoId, FrameFit::Fit, format);
        obs_sceneitem_get_pos(item, &position);
        QCOMPARE(obs_sceneitem_get_alignment(item), uint32_t(OBS_ALIGN_TOP | OBS_ALIGN_LEFT));
        QVERIFY(near(position.x, 0.0f) && near(position.y, 0.0f));
    }

    // O modo vem das settings quando a fonte é refeita (update, troca de formato do projeto).
    void rebuiltSourceKeepsTheMode()
    {
        Input input = videoInput(QStringLiteral(FOURCLIP_TEST_FIXTURES "/azul-com-som.mp4"));
        input.settings.insert(QStringLiteral("frameFit"), QStringLiteral("fill"));
        scenes->update(input, *factory, format);
        QCOMPARE(obs_sceneitem_get_bounds_type(videoItem()), OBS_BOUNDS_SCALE_OUTER);
        QVERIFY(obs_sceneitem_get_bounds_crop(videoItem()));
    }

    // Placeholder (sem arquivo) e input que não existe: nada acontece.
    void inputsWithoutVideoAreIgnored()
    {
        scenes->setFrameFit(EmptyId, FrameFit::Fill, format);
        scenes->setFrameFit(99, FrameFit::Fill, format);
    }
};

QTEST_MAIN(TestObsFrameFit)
#include "tst_obsframefit.moc"
