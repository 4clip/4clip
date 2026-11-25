#include "BrowserSource.h"
#include "CapturedAudio.h"
#include "ObsEngine.h"
#include "PluginInput.h"

#include <QElapsedTimer>
#include <QFile>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

#include <obs.hpp>

#include <algorithm>
#include <atomic>
#include <memory>

using namespace fourclip;
using fourclip::test::CapturedRings;
using fourclip::test::CaptureSink;
using fourclip::test::Listened;

namespace {

constexpr InputId TonePageInput = 1;
constexpr InputId OtherInput = 2;
constexpr InputId PluginPageInput = 3;
constexpr float SilenceDb = -100.0f;

// Tom contínuo de 440 Hz pelo WebAudio, sem gesto do usuário (o obs-browser liga o autoplay).
// O fundo diz o estado do AudioContext: verde tocando, magenta suspenso (autoplay recusado).
const QString TonePage = QStringLiteral(
    "<html><body style=\"margin:0;background:rgb(230,20,150)\"><script>"
    "const ctx = new AudioContext();"
    "const osc = ctx.createOscillator(); osc.frequency.value = 440;"
    "const gain = ctx.createGain(); gain.gain.value = 0.5;"
    "osc.connect(gain); gain.connect(ctx.destination); osc.start();"
    "setInterval(() => { if (ctx.state !== 'running') ctx.resume();"
    "  document.body.style.background = ctx.state === 'running' ? 'rgb(0,255,0)' : 'rgb(230,20,150)'; }, 100);"
    "</script></body></html>");

// O medidor de uma fonte (o mesmo obs_volmeter que um medidor de input usaria): o pico mais alto
// desde o último reset. Chega na thread de áudio da libobs.
class SourceMeter
{
public:
    explicit SourceMeter(obs_source_t *source)
        : m_meter(obs_volmeter_create(OBS_FADER_LOG))
    {
        obs_volmeter_attach_source(m_meter, source);
        obs_volmeter_add_callback(m_meter, onLevels, this);
    }
    ~SourceMeter()
    {
        obs_volmeter_remove_callback(m_meter, onLevels, this);
        obs_volmeter_detach_source(m_meter);
    }
    SourceMeter(const SourceMeter &) = delete;
    SourceMeter &operator=(const SourceMeter &) = delete;

    void reset() { m_peakDb = SilenceDb; }
    float peakDb() const { return m_peakDb; }

private:
    static void onLevels(void *data, const float[], const float peak[], const float[])
    {
        auto *meter = static_cast<SourceMeter *>(data);
        const float loudest = std::max(peak[0], peak[1]);
        if (loudest > meter->m_peakDb)
            meter->m_peakDb = loudest;
    }

    OBSVolMeter m_meter;
    std::atomic<float> m_peakDb{SilenceDb};
};

// A primeira fonte de navegador na árvore do que está no ar (canal 0: a transição do program).
obs_source_t *programBrowserSource()
{
    OBSSourceAutoRelease program = obs_get_output_source(0);
    obs_source_t *found = nullptr;
    const auto visit = [](obs_source_t *, obs_source_t *child, void *data) {
        auto *result = static_cast<obs_source_t **>(data);
        const char *id = obs_source_get_id(child);
        if (!*result && id && qstrcmp(id, "browser_source") == 0)
            *result = child;
    };
    if (program)
        obs_source_enum_full_tree(program, visit, &found);
    return found;
}

} // namespace

// "Áudio da página" do input Navegador com a libobs e o CEF de verdade: uma página local toca um
// tom pelo WebAudio (sem gesto do usuário). Ligado e no ar, o som chega ao medidor da fonte e à
// mixagem do Master (dispositivo de teste, nunca toca), e não aos buses; desligado, silêncio;
// fora do ar, a página toca mas o Master não ouve; o ganho da aba Áudio e o mudo do input valem
// para a página.
class TestObsBrowserAudio : public QObject
{
    Q_OBJECT

private:
    static constexpr int StartMs = 20000;
    static constexpr int ListenMs = 2500;
    static constexpr int DrainMs = 200;
    static constexpr float AudibleDb = -30.0f;
    static constexpr float AudiblePeak = 0.05f;
    static constexpr float SilentPeak = 0.001f;
    static constexpr double QuieterGainDb = -20.0;
    static constexpr float QuieterRatio = 0.3f; // -20 dB é 0,1×; folga para o pico variar

    QTemporaryDir dir;
    CapturedRings rings;
    std::unique_ptr<ObsEngine> engine;
    std::unique_ptr<SourceMeter> meter;

    BrowserSource tonePage(bool pageAudio) const
    {
        BrowserSource page;
        page.url = QUrl::fromLocalFile(dir.filePath(QStringLiteral("tom.html"))).toString();
        page.size = QSize(320, 180);
        page.pageAudio = pageAudio;
        return page;
    }

    Input toneInput(bool pageAudio) const
    {
        const BrowserSource page = tonePage(pageAudio);
        Input input;
        input.id = TonePageInput;
        input.name = QStringLiteral("Tom");
        input.kind = InputKind::Browser;
        input.settings = page.toSettings();
        return input;
    }

    // Input de um plugin qualquer: a página dele chega por setInputWebPage.
    static Input pluginInput()
    {
        Input input;
        input.id = PluginPageInput;
        input.name = QStringLiteral("Plugin");
        input.kind = InputKind::Plugin;
        input.settings = PluginInput::settingsFor(QStringLiteral("teste.plugin"), QStringLiteral("pagina"));
        return input;
    }

    static Input otherInput()
    {
        Input input;
        input.id = OtherInput;
        input.name = QStringLiteral("Título");
        input.kind = InputKind::Title;
        return input;
    }

    // O que chega a cada mixagem daqui em diante (o anel ainda tem o som de antes do comando).
    QHash<QString, Listened> listenFromNow()
    {
        test::listen(rings, DrainMs);
        return test::listen(rings, ListenMs);
    }

    float masterPeak() { return listenFromNow().value(QStringLiteral("master")).peak; }

    // O CEF leva alguns segundos para abrir a página e o AudioContext começar a tocar.
    bool meterHearsWithin(int ms)
    {
        QElapsedTimer clock;
        clock.start();
        while (clock.elapsed() < ms) {
            QTest::qWait(100);
            if (meter && meter->peakDb() > AudibleDb)
                return true;
            if (!meter) {
                if (obs_source_t *page = programBrowserSource())
                    meter = std::make_unique<SourceMeter>(page);
            }
        }
        return false;
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
        QVERIFY(dir.isValid());
        QFile file(dir.filePath(QStringLiteral("tom.html")));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(TonePage.toUtf8());
        file.close();

        ObsEngine::Options options;
        options.audioSinks = [this] { return std::make_unique<CaptureSink>(rings); };
        QString error;
        engine = ObsEngine::create(&error, options);
        if (!engine)
            QSKIP(qPrintable(QStringLiteral("libobs não iniciou: %1").arg(error)));
        if (!engine->supportsWebPages())
            QSKIP("obs-browser fora do pacote (FOURCLIP_WITH_BROWSER=OFF)");
        Project project;
        project.name = QStringLiteral("Áudio da página");
        project.inputs = {toneInput(true), otherInput()};
        engine->loadProject(project);
        engine->setProgramSource(TonePageInput);
        engine->setAudioOutputs({{0, QStringLiteral("master")}, {1, QStringLiteral("bus-a")}});
    }

    void pageAudioOnAirReachesMeterAndMaster()
    {
        QVERIFY2(meterHearsWithin(StartMs), "o tom da página não chegou ao medidor da fonte");
        const QHash<QString, Listened> heard = listenFromNow();
        const float peak = heard.value(QStringLiteral("master")).peak;
        const float busA = heard.value(QStringLiteral("bus-a")).peak;
        qInfo() << "Medidor da página:" << meter->peakDb() << "dB | Master: pico" << peak << "| bus A:" << busA;
        QVERIFY2(peak > AudiblePeak, qPrintable(QStringLiteral("Master com pico %1").arg(peak)));
        QCOMPARE(busA, 0.0f); // o som dos inputs vai só ao Master
    }

    // A aba Áudio (ganho) vale para o som da página, como para um vídeo.
    void inputGainScalesThePage()
    {
        const float full = masterPeak();
        InputAudio audio;
        audio.gainDb = QuieterGainDb;
        engine->setInputAudio(TonePageInput, audio);
        QTest::qWait(300);
        const float quieter = masterPeak();
        qInfo() << "Master sem ganho:" << full << "| com" << QuieterGainDb << "dB:" << quieter;
        QVERIFY(quieter > SilentPeak);
        QVERIFY2(quieter < full * QuieterRatio, qPrintable(QStringLiteral("%1 → %2").arg(full).arg(quieter)));
        engine->setInputAudio(TonePageInput, {});
    }

    // ♪ do cartão (mudo do input): cala a página no ar sem recriá-la; sem o mudo, o som volta.
    // Falhava antes: o mudo do input não chegava ao motor.
    void inputMuteSilencesThePage()
    {
        engine->setInputMuted(TonePageInput, true);
        QVERIFY(obs_source_muted(programBrowserSource()));
        const float muted = masterPeak();
        engine->setInputMuted(TonePageInput, false);
        QVERIFY(!obs_source_muted(programBrowserSource()));
        const float back = masterPeak();
        qInfo() << "Master com o input mudo:" << muted << "| sem o mudo:" << back;
        QVERIFY2(muted < SilentPeak, qPrintable(QStringLiteral("mudo com pico %1").arg(muted)));
        QVERIFY2(back > AudiblePeak, qPrintable(QStringLiteral("sem o mudo com pico %1").arg(back)));
    }

    // Fora do ar (só no preview), a página continua tocando para o medidor, mas o Master não ouve.
    void pageOffAirIsNotInMaster()
    {
        engine->setPreviewSource(TonePageInput);
        engine->setProgramSource(OtherInput);
        QTest::qWait(500);
        meter->reset();
        const float peak = masterPeak();
        qInfo() << "Só no preview: medidor" << meter->peakDb() << "dB | Master: pico" << peak;
        QVERIFY2(peak < SilentPeak, qPrintable(QStringLiteral("Master com pico %1").arg(peak)));
        QVERIFY2(meter->peakDb() > AudibleDb, "a página no preview deveria continuar tocando");
        engine->setProgramSource(TonePageInput);
    }

    // Input mudo com a fonte refeita (updateInput, troca de preset): a página nova nasce muda.
    // Falhava antes: a fonte refeita só seguia o "Áudio da página".
    void mutedInputStaysMutedWhenRebuilt()
    {
        meter.reset(); // a fonte é refeita
        Input muted = toneInput(true);
        muted.muted = true;
        engine->setInputMuted(TonePageInput, true);
        engine->updateInput(muted);
        engine->setProgramSource(TonePageInput);
        obs_source_t *page = programBrowserSource();
        QVERIFY(page);
        QVERIFY(obs_source_muted(page));
        engine->setInputMuted(TonePageInput, false);
        QVERIFY(!obs_source_muted(page));
    }

    // Página web de plugin (setInputWebPage) com som: o ♪ do input vale para ela, também quando o
    // plugin manda a página de novo. Falhava antes: só as camadas e o player ouviam o mudo.
    void pluginPageFollowsInputMute()
    {
        meter.reset();
        engine->addInput(pluginInput());
        engine->setProgramSource(PluginPageInput);
        BrowserSource page = tonePage(true);
        engine->setInputWebPage(PluginPageInput, page);
        obs_source_t *source = programBrowserSource();
        QVERIFY(source);
        QVERIFY(!obs_source_muted(source));

        engine->setInputMuted(PluginPageInput, true);
        QVERIFY(obs_source_muted(source));
        engine->setInputWebPage(PluginPageInput, page); // o plugin manda a página de novo
        QVERIFY(obs_source_muted(source));
        engine->setInputMuted(PluginPageInput, false);
        QVERIFY(!obs_source_muted(source));
        page.pageAudio = false; // a página do plugin sem som continua muda sem o mudo do input
        engine->setInputWebPage(PluginPageInput, page);
        QVERIFY(obs_source_muted(source));

        engine->setProgramSource(TonePageInput);
        engine->removeInput(PluginPageInput);
    }

    // "Áudio da página" desligado: a mesma página no ar, muda e sem som no Master. O medidor da
    // libobs mede antes do mudo (como nos canais do mixer, ObsAudioMixer): quem mostrar o nível
    // do input aplica o mudo, então conferir o mudo é conferir o medidor.
    void pageAudioOffIsSilent()
    {
        meter.reset(); // a fonte pode ser refeita
        engine->updateInput(toneInput(false));
        engine->setProgramSource(TonePageInput);
        QTest::qWait(1000);
        obs_source_t *page = programBrowserSource();
        QVERIFY(page);
        QVERIFY(obs_source_muted(page));
        engine->setInputMuted(TonePageInput, true);
        engine->setInputMuted(TonePageInput, false); // tirar o mudo do input não liga a página
        QVERIFY(obs_source_muted(page));
        const float peak = masterPeak();
        qInfo() << "Desligado: Master com pico" << peak;
        QVERIFY2(peak < SilentPeak, qPrintable(QStringLiteral("Master com pico %1").arg(peak)));
    }

    // Ligado de novo (sem recriar a fonte se o motor não precisar): o som volta.
    void pageAudioBackOnIsHeard()
    {
        meter.reset();
        engine->updateInput(toneInput(true));
        engine->setProgramSource(TonePageInput);
        QVERIFY2(meterHearsWithin(StartMs), "o tom não voltou ao medidor");
        QVERIFY(!obs_source_muted(programBrowserSource()));
        const float peak = masterPeak();
        QVERIFY2(peak > AudiblePeak, qPrintable(QStringLiteral("Master com pico %1").arg(peak)));
    }

    void cleanupTestCase()
    {
        meter.reset();
        if (engine)
            engine->setAudioOutputs({});
        engine.reset();
    }
};

QTEST_MAIN(TestObsBrowserAudio)
#include "tst_obsbrowseraudio.moc"
