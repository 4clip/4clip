#include "AppController.h"

#include "ApiController.h"
#include "AppPreferencesController.h"
#include "AudioModel.h"
#include "AudioRouting.h"
#include "AudioSettingsController.h"
#include "CloudClock.h"
#include "CloudSettingsController.h"
#include "CloudUploadController.h"
#include "CloudUploadFeed.h"
#include "DisplayHost.h"
#include "ThumbnailHost.h"
#include "Engine.h"
#include "ExternalOutputController.h"
#include "GroupModel.h"
#include "GroupsController.h"
#include "InputFilterModel.h"
#include "InputModel.h"
#include "InputsController.h"
#include "LanguageController.h"
#include "Logging.h"
#include "OutputController.h"
#include "MediaController.h"
#include "MediaPackController.h"
#include "MissingMediaController.h"
#include "MultiCorderController.h"
#include "MultiviewController.h"
#include "OnAirWatch.h"
#include "OutputHealth.h"
#include "OverlayController.h"
#include "ProgramLoudness.h"
#include "RundownController.h"
#include "PerformanceStats.h"
#include "PerformanceTestController.h"
#include "ComputerImpact.h"
#include "QtScreenList.h"
#include "PresetLinkController.h"
#include "PresetsController.h"
#include "ExternalPluginsController.h"
#include "PluginEventBridge.h"
#include "PluginRegistry.h"
#include "PluginStoreController.h"
#include "PluginPlatform.h"
#include "RecordingController.h"
#include "ReplayController.h"
#include "SampleRateController.h"
#include "DraftPreviewController.h"
#include "StreamingController.h"
#include "SwitcherController.h"
#include "TransitionsController.h"
#include "SecretStore.h"
#include "MidiController.h"
#include "MidiInput.h"
#include "ShortcutController.h"
#include "ShortcutRunner.h"
#include "SleepInhibitor.h"
#include "SystemColorScheme.h"
#include "SystemSecretStore.h"
#include "TriggerController.h"
#include "VideoSettingsController.h"
#include "WebhookController.h"
#include "WebhookEventSource.h"
#include "WebhookEvents.h"
#include "WebhookScheduler.h"
#include "WorkspaceController.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QJSEngine>
#include <QNetworkAccessManager>
#include <QSettings>
#include <QStandardPaths>

namespace take {

namespace {

AppController *s_instance = nullptr;

// Arquivo de dados do Take (histórico dos webhooks, fila de envio). Com TAKE_SETTINGS, numa
// pasta ao lado do .ini (capturas e testes manuais não sujam os dados de quem usa o Take).
QString dataFile(const QString &area, const QString &name)
{
    const QString settings = qEnvironmentVariable("TAKE_SETTINGS");
    const QString folder = settings.isEmpty()
        ? QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QLatin1Char('/') + area
        : QFileInfo(settings).absolutePath() + QLatin1Char('/') + QFileInfo(settings).completeBaseName()
            + QLatin1Char('-') + area;
    return folder + QLatin1Char('/') + name;
}

} // namespace

// TAKE_SETTINGS=arquivo.ini guarda as configurações (idioma, presets recentes) num arquivo
// à parte: capturas e testes manuais sem mexer nas configurações de quem usa o Take.
QSettings *AppController::createSettings(QObject *parent)
{
    const QString path = qEnvironmentVariable("TAKE_SETTINGS");
    return path.isEmpty() ? new QSettings(parent) : new QSettings(path, QSettings::IniFormat, parent);
}

AppController::AppController(Engine *engine, QObject *parent)
    : QObject(parent)
    , m_engine(engine)
    , m_inputs(new InputModel(this))
    , m_visibleInputs(new InputFilterModel(this))
    , m_groups(new GroupModel(m_inputs, this))
    , m_audio(new AudioModel(this))
    , m_transitions(new TransitionsController(this))
    , m_switcher(new SwitcherController(engine, m_inputs, m_transitions, this))
    , m_overlays(new OverlayController(engine, m_inputs, this))
    , m_secrets(makeSystemSecretStore())
    , m_streaming(new StreamingController(m_secrets.get(), this))
    , m_recording(new RecordingController([this] { return m_projectName; }, {}, this))
    , m_output(new OutputController(engine, m_streaming, m_recording, this))
    , m_multiCorder(new MultiCorderController({engine, m_inputs, m_recording, m_output}, this))
    , m_replay(new ReplayController(engine, m_recording, this))
    , m_draftPreview(new DraftPreviewController(engine, m_inputs, this))
    , m_stats(new PerformanceStats(engine, this))
    , m_inputLibrary(new InputsController(engine, m_inputs, m_switcher, m_overlays, this))
    , m_triggers(new TriggerController(m_inputs, m_switcher, m_overlays, m_output, this))
    , m_groupLibrary(new GroupsController(m_groups, m_inputs, this))
    , m_health(new OutputHealth(engine, m_output, this))
    , m_loudness(new ProgramLoudness(engine, this))
    , m_media(new MediaController(engine, m_inputs, this))
    , m_rundown(new RundownController(m_inputs, m_switcher, this))
    , m_workspace(new WorkspaceController(this))
    , m_settings(createSettings(this))
    , m_presets(new PresetsController(PresetHistory(m_settings),
                                      {[this] { return currentProject(); },
                                       [this](const Project &project) { openProject(project); },
                                       [this](const QString &name, const QString &description) {
                                           renameProject(name, description);
                                       }},
                                      this))
    , m_language(new LanguageController(QStringLiteral(":/i18n"), m_settings, this))
    , m_shortcutRunner(
          new ShortcutRunner({m_inputs, m_switcher, m_overlays, m_output, m_media, nullptr, m_multiCorder, m_replay}, this))
    , m_shortcuts(new ShortcutController(m_settings, m_inputs, m_shortcutRunner, this))
    , m_displays(new DisplayHost(engine, this))
    , m_thumbnails(new ThumbnailHost(engine, this))
    , m_audioSettings(new AudioSettingsController(engine, this))
{
    Q_ASSERT(engine);

    m_visibleInputs->setSourceModel(m_inputs);
    createExternalOutputs(engine);
    // Depois das saídas externas: o formato fica travado com elas no ar, e fechar o Take com
    // elas ligadas pergunta antes. Um só "algo no ar" para as duas regras.
    m_onAir = new OnAirWatch(m_output, m_externalOutputs, this);
    m_onAir->watchMultiCorder(m_multiCorder);
    m_videoSettings = new VideoSettingsController({engine, m_inputs, m_onAir}, this);
    connect(m_videoSettings, &VideoSettingsController::changed, this, &AppController::formatLabelChanged);
    // Links take://open: com algo no ar o preset não é trocado por link.
    m_presetLink = new PresetLinkController({m_presets, [this] { return m_onAir->onAir(); }}, this);
    connect(m_presetLink, &PresetLinkController::refused, this, &AppController::showNotice);
    createAudio(engine);
    createPreferences();
    createPerformanceTest(engine);
    createMidi();
    createPresetMedia(engine);
    createPlugins(engine);
    // API (Configurações › API e WebSocket): liga os servidores que estavam ligados.
    m_api = new ApiController({m_settings,
                               m_secrets.get(),
                               {m_inputs, m_switcher, m_overlays, m_output, m_media, m_multiCorder, m_replay,
                                {m_audio, m_audioRouting, m_audioSettings}, m_transitions},
                               m_audio,
                               m_stats},
                              this);
    createCloudUpload(engine);
    createWebhooks(engine);

    connect(engine, &Engine::sequencePositionChanged, m_inputs, &InputModel::setSequencePosition);
    connect(engine, &Engine::mediaStatusChanged, m_inputs, &InputModel::setMediaStatus);

    connect(engine, &Engine::errorOccurred, this, &AppController::showError);
    connect(m_presets, &PresetsController::failed, this, &AppController::showError);
    connect(m_audioSettings, &AudioSettingsController::errorOccurred, this, &AppController::showError);
    // A aba aberta na grade foi apagada: volta para "Todos".
    connect(m_groupLibrary, &GroupsController::removed, this, [this](const QString &key) {
        if (m_currentGroup == key)
            setCurrentGroup({});
    });
    connect(m_output, &OutputController::failed, this, &AppController::showError);
    connect(m_recording, &RecordingController::failed, this, &AppController::showError);
    connect(m_multiCorder, &MultiCorderController::failed, this, &AppController::showError);
    connect(m_replay, &ReplayController::failed, this, &AppController::showError);
    connect(m_replay, &ReplayController::saved, this, &AppController::showNotice);
    connect(m_cloudUpload, &CloudUploadController::notice, this, &AppController::showNotice);
    // Stinger que não pôde rodar (arquivo sumido, ou a libobs não abriu): virou Fade.
    connect(m_transitions, &TransitionsController::warning, this, &AppController::showNotice);
    connect(engine, &Engine::transitionFallback, this, &AppController::showNotice);

    // Textos traduzidos no C++ e lidos pelo QML precisam avisar quando o idioma muda.
    connect(m_language, &LanguageController::changed, this, [this] {
        m_inputLibrary->retranslate();
        m_draftPreview->retranslate();
        m_presets->retranslate();
        m_streaming->retranslate();
        m_groupLibrary->retranslate();
        m_shortcuts->retranslate();
        m_plugins->retranslate();
        m_externalPlugins->retranslate();
        m_pluginStore->setLanguage(m_language->effective());
        m_api->retranslate();
        m_webhooks->retranslate();
        m_videoSettings->retranslate();
        m_cloudSettings->retranslate();
        m_cloudUpload->retranslate();
        emit languageChanged();
    });
}

AppController::~AppController()
{
    // Antes do relógio (m_webhookScheduler), que eles usam.
    m_triggers->setWebhooks(nullptr);
    delete m_webhookEvents;
    delete m_webhooks;
    delete m_cloudUpload; // antes das opções e do relógio dele (m_cloudClock)
    delete m_cloudSettings;
    if (s_instance == this)
        s_instance = nullptr;
}

AppController *AppController::create(QQmlEngine *, QJSEngine *)
{
    Q_ASSERT_X(s_instance, "AppController::create", "chame setInstance() antes de carregar o QML");
    QJSEngine::setObjectOwnership(s_instance, QJSEngine::CppOwnership);
    return s_instance;
}

void AppController::setInstance(AppController *instance)
{
    s_instance = instance;
}

void AppController::openProject(const Project &project)
{
    m_webhookEvents->beginProjectChange(); // abrir é preset.loaded, não input.added/program
    m_projectName = project.name;
    m_projectDescription = project.description;
    m_videoSettings->reset(project.format);
    m_videoSettings->resetProcessing(project.processing);
    m_audioSettings->reset(project.audio);

    // Ordem importa: os modelos primeiro (os controladores validam ids contra eles),
    // depois o motor, depois o estado do switcher.
    m_inputs->setInputs(project.inputs);
    m_groups->setGroups(project.groups);
    m_audio->setChannels(project.audioChannels);
    m_streaming->reset(project.streaming);
    m_rundown->reset(project.rundown);
    m_workspace->reset(project.layout);
    m_shortcuts->reset(project.shortcuts);
    m_transitions->reset(project.transitions);
    m_engine->loadProject(project);
    m_audioRouting->reset(); // só o Master e os buses ativos valem no motor
    m_recording->reset(project.recording); // depois do motor: o replay do preset liga no vídeo novo
    m_triggers->reset(project.program); // antes do switcher: abrir não dispara gatilhos
    m_switcher->reset(project.program, project.preview);
    m_overlays->reset(project.overlays);
    m_webhookEvents->endProjectChange();
    m_externalOutputs->reset(project.outputs.outputs); // depois do motor: NDI etc. pedem a ele
    m_multiview->reset(project.outputs.multiview);

    setCurrentGroup({});
    setSearchText({});
    emit projectChanged();
}

Project AppController::currentProject() const
{
    Project project;
    project.name = m_projectName;
    project.description = m_projectDescription;
    project.format = m_videoSettings->format();
    project.processing = m_videoSettings->processing();
    project.audio = m_audioSettings->settings();
    project.groups = m_groups->groups();
    project.inputs = m_inputs->inputs();
    project.audioChannels = m_audio->channels();
    project.program = m_switcher->programId();
    project.preview = m_switcher->previewId();
    project.overlays = m_overlays->channels();
    project.streaming = m_streaming->settings();
    project.recording = m_recording->settings();
    project.rundown = m_rundown->rundown();
    project.layout = m_workspace->layout();
    project.outputs = {m_externalOutputs->settings(), m_multiview->settings()};
    project.shortcuts = m_shortcuts->presetShortcuts();
    project.transitions = m_transitions->buttons();
    return project;
}

void AppController::createExternalOutputs(Engine *engine)
{
    m_screens = new QtScreenList(this);
    m_externalOutputs = new ExternalOutputController(engine, m_screens, m_inputs, this);
    m_multiview = new MultiviewController(m_inputs, m_switcher, this);
    // O botão Tela cheia do rodapé e a saída do telão nas Configurações são o mesmo interruptor.
    // Se as saídas recusam (as quatro já em uso), o botão volta a mostrar o que valeu.
    connect(m_output, &OutputController::fullscreenOutputChanged, m_externalOutputs, [this] {
        m_externalOutputs->setScreenOutputActive(m_output->fullscreenOutput());
        m_output->setFullscreenOutput(m_externalOutputs->screenOutputActive());
    });
    connect(m_externalOutputs, &ExternalOutputController::screenOutputActiveChanged, m_output,
            [this] { m_output->setFullscreenOutput(m_externalOutputs->screenOutputActive()); });
}

// Áudio: o operador mexe no modelo, o motor aplica; o motor mede, o modelo mostra. O
// roteamento para os buses passa pelo AudioRouting (só buses ativos chegam ao motor).
void AppController::createAudio(Engine *engine)
{
    connect(m_audio, &AudioModel::volumeChanged, engine, &Engine::setAudioVolume);
    connect(m_audio, &AudioModel::muteChanged, engine, &Engine::setAudioMuted);
    connect(engine, &Engine::audioLevels, m_audio, &AudioModel::setLevels);
    m_audioRouting = new AudioRouting(engine, m_audio, m_audioSettings, this);
    m_sampleRate = new SampleRateController(m_settings, engine->audioSampleRate(), this);
}

// Configurações › Geral. Confirmar ao fechar usa o mesmo "algo no ar" que trava o formato.
void AppController::createPreferences()
{
    m_sleepInhibitor = makeSystemSleepInhibitor();
    m_colorScheme = makeSystemColorScheme();
    m_preferences = new AppPreferencesController(
        {m_settings, m_sleepInhibitor.get(), m_onAir, MediaFolder::systemDefault(), m_colorScheme.get()}, this);
}

// Configurações › Vídeo: o teste usa o mesmo "algo no ar" (e o replay) e o encoder da gravação;
// o impacto estima pelo último teste e pelo que o projeto tem.
void AppController::createPerformanceTest(Engine *engine)
{
    m_performanceTest = new PerformanceTestController(
        {engine, m_settings, m_onAir, m_replay, [this] { return m_recording->programEncoding(); }, {}}, this);
    m_computerImpact =
        new ComputerImpact({m_performanceTest, m_videoSettings, m_inputs, m_streaming, m_recording}, this);
}

// Pads MIDI disparam os mesmos atalhos do teclado. CoreMIDI no Mac; nada nos testes e capturas.
void AppController::createMidi()
{
    m_midiInput = makeSystemMidiInput();
    m_midi = new MidiController(m_midiInput.get(), m_shortcuts, this);
}

// Localizar… (arquivos movidos) e empacotar mídias, em volta dos presets.
void AppController::createPresetMedia(Engine *engine)
{
    m_missingMedia = new MissingMediaController(
        {engine, m_inputs, m_presets, m_switcher, m_overlays, [this] { return m_preferences->mediaFolder(); }}, this);
    m_mediaPack = new MediaPackController({m_presets, [this] { return currentProject(); }, {}}, this);
    connect(m_missingMedia, &MissingMediaController::failed, this, &AppController::showError);
    connect(m_mediaPack, &MediaPackController::failed, this, &AppController::showError);
}

// Plugins (Configurações › Plugins). Os do Take entram pelo main (registerBuiltinPlugins).
void AppController::createPlugins(Engine *engine)
{
    PluginContext::Services services;
    services.inputs = m_inputs;
    services.engine = engine;
    services.secrets = m_secrets.get();
    services.storageRoot = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
        + QStringLiteral("/plugins");
    services.onAir = [this] { return inputsOnAir(); };
    services.isReservedEvent = &WebhookEvents::isReserved; // nenhum plugin publica stream.started
    m_plugins = new PluginRegistry(m_settings, std::move(services), this);
    m_shortcutRunner->setPluginActions(m_plugins);
    m_triggers->setPluginActions(m_plugins);
    m_shortcuts->setPluginActions(m_plugins);
    connect(m_plugins, &PluginRegistry::changed, m_shortcuts, &ShortcutController::pluginActionsChanged);
    createInstalledPlugins();
}

// Plugins instalados e a loja. Os instalados entram no registro pelo main (loadInstalled), antes
// do activateSaved; uma versão nova espera o plugin sair do program e dos overlays.
void AppController::createInstalledPlugins()
{
    const auto onAir = [this] {
        QList<InputId> result{m_switcher->programId()};
        for (InputId overlay : m_overlays->channels())
            result.append(overlay);
        return result;
    };
    m_externalPlugins = new ExternalPluginsController({m_settings, m_plugins, m_inputs, onAir,
                                                       ExternalPluginsController::defaultRoot(), {}},
                                                      this);
    connect(m_switcher, &SwitcherController::programIdChanged, m_externalPlugins,
            &ExternalPluginsController::applyPendingVersions);
    connect(m_overlays, &OverlayController::channelsChanged, m_externalPlugins,
            &ExternalPluginsController::applyPendingVersions);
    connect(m_externalPlugins, &ExternalPluginsController::failed, this, &AppController::showError);
    connect(m_externalPlugins, &ExternalPluginsController::installed, this,
            [this](const QString &name) { showNotice(tr("%1 instalado.").arg(name)); });
    m_pluginStore = new PluginStoreController({m_settings, new QNetworkAccessManager(this), m_externalPlugins,
                                               QCoreApplication::applicationVersion(),
                                               plugin::packages::PluginPlatform::current(), {}},
                                              this);
    connect(m_pluginStore, &PluginStoreController::failed, this, &AppController::showError);
}

// Webhooks (Configurações › Webhooks): eventos do switcher pelo mesmo ApiState da API.
void AppController::createWebhooks(Engine *engine)
{
    m_webhookScheduler = std::make_unique<QtWebhookScheduler>();
    const QString version = QCoreApplication::applicationVersion();
    const auto projectName = [this] { return m_projectName; };
    m_webhooks = new WebhookController({m_settings, m_secrets.get(), m_inputs, m_webhookScheduler.get(),
                                        dataFile(QStringLiteral("webhooks"), QStringLiteral("deliveries.json")), projectName, version},
                                       this);
    WebhookEventSource::Parts parts;
    parts.state = m_api->state();
    parts.inputs = m_inputs;
    parts.switcher = m_switcher;
    parts.output = {engine, m_output, m_streaming, m_videoSettings, [] { return QDateTime::currentDateTime(); }};
    parts.system = {engine, m_presets, m_stats, m_inputs, projectName, version,
                    [this] { return m_performanceTest && m_performanceTest->running(); }};
    parts.cloud = m_cloudUpload;
    m_webhookEvents = new WebhookEventSource(std::move(parts), this);
    connect(m_webhookEvents, &WebhookEventSource::occurred, m_webhooks, &WebhookController::publish);
    m_triggers->setWebhooks(m_webhooks);
    new PluginEventBridge(m_plugins, m_webhooks, m_api->state(), this); // hymn.changed e outros de plugins
    // Agora, e não pela fila de eventos: o main abre o preset de início antes do laço de
    // eventos, e app.started precisa sair antes do preset.loaded dele.
    m_webhookEvents->announceStartup();
}

// Envio das gravações para a nuvem: opções deste computador, fila persistente (retoma ao abrir)
// e o que alimenta a fila (gravações fechadas, ISO, replay, transmissão no ar).
void AppController::createCloudUpload(Engine *engine)
{
    m_cloudClock = std::make_unique<QtCloudClock>();
    CloudSettingsController::Dependencies options;
    options.settings = m_settings;
    options.secrets = m_secrets.get();
    options.network = new QNetworkAccessManager(this);
    options.clock = m_cloudClock.get();
    m_cloudSettings = new CloudSettingsController(options, this);
    const QString queueFile = dataFile(QStringLiteral("cloud"), QStringLiteral("uploads.json"));
    m_cloudUpload = new CloudUploadController({m_cloudSettings, m_cloudClock.get(), queueFile}, this);
    new CloudUploadFeed({engine, m_output, m_multiCorder, m_recording, m_cloudUpload}, this);
}

// Do mais importante ao menos: program, overlays (do 1 ao 4), preview.
QList<InputId> AppController::inputsOnAir() const
{
    QList<InputId> result{m_switcher->programId()};
    for (InputId overlay : m_overlays->channels())
        result.append(overlay);
    result.append(m_switcher->previewId());
    result.removeAll(NoInput);
    return result;
}

void AppController::renameProject(const QString &name, const QString &description)
{
    m_projectName = name;
    m_projectDescription = description;
    emit projectChanged();
}

void AppController::showError(const QString &message)
{
    qCWarning(lcEngine).noquote() << message;
    m_lastError = message;
    emit lastErrorChanged();
}

void AppController::showNotice(const QString &message)
{
    qCInfo(lcApp).noquote() << message;
    m_notice = message;
    emit noticeChanged();
}

void AppController::dismissNotice()
{
    if (m_notice.isEmpty())
        return;
    m_notice.clear();
    emit noticeChanged();
}

void AppController::dismissError()
{
    if (m_lastError.isEmpty())
        return;
    m_lastError.clear();
    emit lastErrorChanged();
}

QString AppController::formatLabel() const
{
    return m_videoSettings->format().label();
}

QString AppController::engineName() const
{
    return m_engine ? m_engine->name() : QString();
}

void AppController::setCurrentGroup(const QString &groupKey)
{
    if (m_currentGroup == groupKey)
        return;
    m_currentGroup = groupKey;
    m_visibleInputs->setGroup(groupKey);
    emit currentGroupChanged();
}

void AppController::setSearchText(const QString &text)
{
    if (m_searchText == text)
        return;
    m_searchText = text;
    m_visibleInputs->setSearch(text);
    emit searchTextChanged();
}

} // namespace take
