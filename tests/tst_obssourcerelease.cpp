#include "ObsCameraTypes.h"
#include "ObsEngine.h"
#include "ObsSignalProbe.h"
#include "ObsSourceRelease.h"

#include <QElapsedTimer>
#include <QStandardPaths>
#include <QTest>

#include <obs.hpp>

#include <memory>
#include <utility>
#include <vector>

using namespace fourclip;

// Regressão do crash ao encerrar o tour: na troca de projeto, a câmera antiga parava na thread de
// destruição da libobs enquanto a nova do mesmo aparelho abria, e o CoreMediaIO derrubava o app.
// `ObsSourceRelease::watch` precisa vigiar câmeras (as três versões do mac-avcapture) além dos
// streams. A câmera dos testes é do tipo que a fábrica cria, sem aparelho escolhido ("device"
// vazio: o plugin não abre câmera nem pede permissão). A decisão do watch
// (`holdsExclusiveResource`) é conferida pelo id e pela sonda; os tipos instalados e os da
// fábrica (`ObsCameraTypes::Preferred`), pelo id; e o watch em si com a câmera e com fontes de
// mídia com e sem o contador de sinal.
class TestObsSourceRelease : public QObject
{
    Q_OBJECT

private:
    std::unique_ptr<ObsEngine> engine;

    // Fonte de vídeo assíncrono sem arquivo (não abre nada): aceita o contador de sinal, que é
    // um filtro de vídeo assíncrono, como a ffmpeg_source de rede do input Stream.
    static OBSSourceAutoRelease mediaSource(const char *name)
    {
        return obs_source_create_private("ffmpeg_source", name, nullptr);
    }

    // Tipos de input registrados cujo id é de câmera do macOS (com e sem versão).
    static std::vector<std::pair<QByteArray, QByteArray>> installedCameraTypes()
    {
        std::vector<std::pair<QByteArray, QByteArray>> found;
        const char *id = nullptr;
        const char *unversioned = nullptr;
        for (size_t index = 0; obs_enum_input_types2(index, &id, &unversioned); ++index) {
            const QByteArray type(id);
            if (type.startsWith("macos-avcapture") || type.startsWith("av_capture_input"))
                found.emplace_back(type, QByteArray(unversioned));
        }
        return found;
    }

    // O id sem versão de um tipo registrado; vazio se esta libobs não o tem.
    static QByteArray unversionedIdOf(const char *type)
    {
        const char *id = nullptr;
        const char *unversioned = nullptr;
        for (size_t index = 0; obs_enum_input_types2(index, &id, &unversioned); ++index) {
            if (qstrcmp(id, type) == 0)
                return QByteArray(unversioned);
        }
        return {};
    }

    // Câmera do primeiro tipo da fábrica que esta libobs tem, sem aparelho: nunca abre a câmera.
    static OBSSourceAutoRelease idleCamera(const char *name)
    {
        for (const char *type : ObsCameraTypes::Preferred) {
            if (unversionedIdOf(type).isEmpty())
                continue;
            OBSDataAutoRelease settings = obs_data_create();
            obs_data_set_string(settings, "device", "");
            return obs_source_create_private(type, name, settings);
        }
        return nullptr;
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QString error;
        engine = ObsEngine::create(&error);
        if (!engine)
            QSKIP(qPrintable(QStringLiteral("libobs não iniciou: %1").arg(error)));
    }

    void cleanupTestCase() { engine.reset(); }

    void cameraIdsAreRecognized()
    {
        QVERIFY(ObsCameraTypes::isCameraType("macos-avcapture"));
        QVERIFY(ObsCameraTypes::isCameraType("macos-avcapture-fast"));
        QVERIFY(ObsCameraTypes::isCameraType("av_capture_input"));
        QVERIFY(!ObsCameraTypes::isCameraType("ffmpeg_source"));
        QVERIFY(!ObsCameraTypes::isCameraType("color_source"));
        QVERIFY(!ObsCameraTypes::isCameraType("screen_capture"));
        QVERIFY(!ObsCameraTypes::isCameraType(nullptr));
    }

    // A resolução que chega ao plugin de câmera: aceita grava use_preset e o preset do
    // AVFoundation; automática ou recusada pelo aparelho não grava nada (padrão do plugin).
    void cameraResolutionGoesToThePluginOnlyWhenAccepted()
    {
        const QStringList supported = {QStringLiteral("1920x1080"), QStringLiteral("1280x720")};

        OBSDataAutoRelease accepted = obs_data_create();
        QVERIFY(ObsCameraTypes::applyResolution(accepted, QStringLiteral("1280x720"), supported));
        QVERIFY(obs_data_has_user_value(accepted, "use_preset"));
        QVERIFY(obs_data_get_bool(accepted, "use_preset"));
        QCOMPARE(QByteArray(obs_data_get_string(accepted, "preset")),
                 QByteArray("AVCaptureSessionPreset1280x720"));

        OBSDataAutoRelease automatic = obs_data_create();
        QVERIFY(ObsCameraTypes::applyResolution(automatic, QStringLiteral("auto"), supported));
        QVERIFY(!obs_data_has_user_value(automatic, "use_preset"));
        QVERIFY(!obs_data_has_user_value(automatic, "preset"));

        OBSDataAutoRelease refused = obs_data_create();
        QVERIFY(!ObsCameraTypes::applyResolution(refused, QStringLiteral("3840x2160"), supported));
        QVERIFY(!obs_data_has_user_value(refused, "use_preset"));
        QVERIFY(!obs_data_has_user_value(refused, "preset"));
    }

    // A regressão do crash: câmera é vigiada mesmo sem sonda de sinal (antes só o stream era).
    void watchHoldsCamerasAndStreams()
    {
        QVERIFY(ObsSourceRelease::holdsExclusiveResource("macos-avcapture", false));
        QVERIFY(ObsSourceRelease::holdsExclusiveResource("macos-avcapture-fast", false));
        QVERIFY(ObsSourceRelease::holdsExclusiveResource("av_capture_input", false));
        QVERIFY(ObsSourceRelease::holdsExclusiveResource("ffmpeg_source", true));
        QVERIFY(!ObsSourceRelease::holdsExclusiveResource("ffmpeg_source", false));
        QVERIFY(!ObsSourceRelease::holdsExclusiveResource("color_source", false));
        QVERIFY(!ObsSourceRelease::holdsExclusiveResource(nullptr, false));
    }

    // Toda versão do plugin de câmera que esta libobs registra é reconhecida pelo id sem versão.
    // O mac-avcapture-legacy (av_capture_input v1/v2) não carrega nos macOS novos; os ids dele
    // ficam cobertos por cameraIdsAreRecognized.
    void installedCameraTypesAreRecognized()
    {
        const auto types = installedCameraTypes();
        if (types.empty())
            QSKIP("mac-avcapture não carregou nesta libobs");
        for (const auto &[type, unversioned] : types)
            QVERIFY2(ObsCameraTypes::isCameraType(unversioned.constData()), type.constData());
    }

    // Todo tipo que a fábrica cria e esta libobs registra é vigiado: um tipo de câmera novo na
    // fábrica sem o id sem versão em ObsCameraTypes::Unversioned falha aqui.
    void factoryCameraTypesAreRecognized()
    {
        int registered = 0;
        for (const char *type : ObsCameraTypes::Preferred) {
            const QByteArray unversioned = unversionedIdOf(type);
            if (unversioned.isEmpty())
                continue;
            ++registered;
            QVERIFY2(ObsCameraTypes::isCameraType(unversioned.constData()), type);
        }
        if (registered == 0)
            QSKIP("nenhum tipo de câmera da fábrica nesta libobs");
    }

    // A regressão do crash com a fonte de verdade: a câmera (sem sonda de sinal) é vigiada e,
    // solta, a espera só volta quando a libobs já a destruiu (stopRunning feito).
    void watchHoldsARealCameraUntilItIsDestroyed()
    {
        OBSSourceAutoRelease camera = idleCamera("Câmera que sai");
        if (!camera)
            QSKIP("nenhum tipo de câmera da fábrica nesta libobs");
        QVERIFY(!ObsSignalProbe::frames(camera).has_value());

        const auto watched = ObsSourceRelease::watch({camera.Get()});
        QCOMPARE(watched.size(), std::size_t(1));

        camera = nullptr; // como releaseSources
        ObsSourceRelease::waitUntilReleased(watched);
        QVERIFY(obs_weak_source_expired(watched.front()));
    }

    void watchKeepsOnlySourcesHoldingSomethingExclusive()
    {
        OBSSourceAutoRelease plain = mediaSource("Vídeo");
        OBSSourceAutoRelease stream = mediaSource("Stream de mentira");
        QVERIFY(plain && stream);
        ObsSignalProbe::attach(stream); // como ObsStreamSource::create

        const auto watched = ObsSourceRelease::watch({plain.Get(), nullptr, stream.Get()});
        QCOMPARE(watched.size(), std::size_t(1));
        OBSSourceAutoRelease held = obs_weak_source_get_source(watched.front());
        QCOMPARE(held.Get(), stream.Get());
    }

    void waitReturnsOnceTheWatchedSourceIsGone()
    {
        OBSSourceAutoRelease stream = mediaSource("Stream que sai");
        QVERIFY(stream);
        ObsSignalProbe::attach(stream);
        const auto watched = ObsSourceRelease::watch({stream.Get()});
        QCOMPARE(watched.size(), std::size_t(1));

        stream = nullptr; // como releaseSources: quem chama solta antes de esperar
        QElapsedTimer waiting;
        waiting.start();
        ObsSourceRelease::waitUntilReleased(watched);
        QVERIFY(obs_weak_source_expired(watched.front()));
        QVERIFY(waiting.elapsed() < ObsSourceRelease::ReleaseTimeoutMs);
    }
};

QTEST_MAIN(TestObsSourceRelease)
#include "tst_obssourcerelease.moc"
