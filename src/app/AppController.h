#pragma once

#include "Project.h"
#include "LicenseController.h"

#include <QObject>
#include <QPointer>

#include <memory>
#include <QString>
#include <QtQml/qqmlregistration.h>

class QJSEngine;
class QSettings;
class QQmlEngine;

namespace fourclip {

class ApiController;
class AppPreferencesController;
class AudioChannelChecks;
class AudioChannelsController;
class AudioInputProbe;
class AudioInputWatch;
class ComputerOutputController;
class InputAudioController;
class InputAudioState;
class AudioModel;
class AudioRouting;
class AudioSettingsController;
class BusOutputUse;
class HeadphonesSolo;
class SampleRateController;
class CloudClock;
class CloudSettingsController;
class CloudUploadController;
class DisplayHost;
class ThumbnailHost;
class Engine;
class ExternalOutputController;
class GroupModel;
class GroupsController;
class InputFilterModel;
class InputMeterFeed;
class InputModel;
class InputSecrets;
class InputSignalWatch;
class InputsController;
class FileDropController;
class LanguageController;
class OutputController;
class MediaController;
class MediaPackController;
class MissingMediaController;
class MultiCorderController;
class MultiviewController;
class NdiDiscoveryController;
class SlideConversionController;
class OnAirWatch;
class OnboardingController;
class OutputHealth;
class OverlayController;
class ProgramLoudness;
class ColorPickerController;
class CurrentTabController;
class PlaylistController;
class RundownController;
class SmartTabModel;
class StreamConnectionTest;
class MidiController;
class MidiInput;
class ShortcutController;
class ShortcutRunner;
class PresetLinkController;
class PresetsController;
class PluginRegistry;
class PluginRundownCues;
class ExternalPluginsController;
class PluginStoreController;
class PerformanceStats;
class PerformanceTestController;
class ComputerImpact;
class RecordingController;
class ReplayController;
class BrowserController;
class BrowserInteractionController;
class DraftPreviewController;
class ScreenList;
class SecretStore;
class LicenseServer;
class LicenseStorage;
class SleepInhibitor;
class SystemColorScheme;
class StreamingController;
class SwitcherController;
class StingerPreload;
class TourController;
class TrainingMode;
class AssistantController;
class AssistantSettingsController;
class UpdateController;
class TransitionsController;
class TriggerController;
class VideoSettingsController;
class WebhookController;
class WebhookEventSource;
class WebhookScheduler;
class WorkspaceController;

// Raiz de composição, exposta ao QML como o singleton `App`.
//
// Não guarda regra de negócio: cria os modelos e controladores, liga cada um ao
// motor e abre projetos. Cada área da interface fala com o seu controlador:
//   App.inputLibrary  adicionar, editar, duplicar e remover inputs
//   App.fileDrop  arquivos arrastados do Finder/Explorer para a grade viram inputs
//   App.draftPreview  prévia ao vivo do diálogo "Adicionar input" (VideoTarget.Draft)
//   App.ndiSources  fontes NDI na rede (aba NDI do "Adicionar input")
//   App.slideConversion  apresentações (.pptx, .key…) convertidas em PDF para o input Slides
//   App.browser   input Navegador: recarregar a página
//   App.language  idioma da interface (escolha guardada, troca ao vivo)
//   App.preferences  preferências deste computador (pasta de mídia, fechar, repouso, tema)
//   App.switcher  preview, program, transições, FTB
//   App.transitions  os 4 botões de transição (Configurações › Transições)
//   App.overlays  overlays 1–3
//   App.output    gravação, transmissão, tela cheia
//   App.multiCorder / App.replay  MultiCorder (ISO por input) e replay (últimos segundos)
//   App.updates   atualização do próprio 4clip (procurar, baixar fora do ar, instalar ao fechar)
//   App.cloudSettings / App.cloudUpload  envio para a nuvem: opções, destinos (S3, Google Drive)
//                 e conta do Google; a fila de envio
//   App.externalOutputs / App.multiview  saídas externas (telão, NDI) e multiview
//   App.stats     FPS, render, CPU, GPU
//   App.shortcuts atalhos de teclado e pads MIDI (gerais e do preset)
//   App.midi      controladores MIDI detectados (Configurações › Atalhos e controladores)
//   App.displays  superfícies de vídeo nativas (VideoSurface.host)
//   App.thumbnails miniaturas desenhadas pelo QML (ThumbnailView.host)
//   App.api       API por WebSocket e HTTP (servidores, token, clientes conectados)
//   App.webhooks  webhooks: cadastro, entregas recentes, teste (Configurações › Webhooks)
//   App.onboarding / App.tour / App.training  boas-vindas, tour do primeiro evento e o modo
//                 treino dele (saídas e webhooks desligados)
//   App.presetLink links fourclip://open?preset=<nome> (abrir o 4clip com um preset)
//   App.presets / App.missingMedia / App.mediaPack  presets, Localizar… e empacotar mídias
//   App.inputs / App.visibleInputs / App.groups / App.audio  modelos de lista
class AppController : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(App)
    QML_SINGLETON

    // Tipos das propriedades abaixo são só declarados aqui; o moc precisa deles completos.
    Q_MOC_INCLUDE("ApiController.h")
    Q_MOC_INCLUDE("AssistantController.h")
    Q_MOC_INCLUDE("AssistantSettingsController.h")
    Q_MOC_INCLUDE("AppPreferencesController.h")
    Q_MOC_INCLUDE("AudioModel.h")
    Q_MOC_INCLUDE("UpdateController.h")
    Q_MOC_INCLUDE("AudioRouting.h")
    Q_MOC_INCLUDE("AudioChannelChecks.h")
    Q_MOC_INCLUDE("AudioChannelsController.h")
    Q_MOC_INCLUDE("AudioInputProbe.h")
    Q_MOC_INCLUDE("ComputerOutputController.h")
    Q_MOC_INCLUDE("InputAudioController.h")
    Q_MOC_INCLUDE("InputAudioState.h")
    Q_MOC_INCLUDE("AudioSettingsController.h")
    Q_MOC_INCLUDE("BusOutputUse.h")
    Q_MOC_INCLUDE("HeadphonesSolo.h")
    Q_MOC_INCLUDE("BrowserController.h")
    Q_MOC_INCLUDE("BrowserInteractionController.h")
    Q_MOC_INCLUDE("CloudSettingsController.h")
    Q_MOC_INCLUDE("CloudUploadController.h")
    Q_MOC_INCLUDE("VideoSettingsController.h")
    Q_MOC_INCLUDE("DisplayHost.h")
    Q_MOC_INCLUDE("ThumbnailHost.h")
    Q_MOC_INCLUDE("GroupModel.h")
    Q_MOC_INCLUDE("GroupsController.h")
    Q_MOC_INCLUDE("InputFilterModel.h")
    Q_MOC_INCLUDE("InputModel.h")
    Q_MOC_INCLUDE("InputsController.h")
Q_MOC_INCLUDE("FileDropController.h")
    Q_MOC_INCLUDE("LanguageController.h")
    Q_MOC_INCLUDE("OnboardingController.h")
    Q_MOC_INCLUDE("OutputController.h")
    Q_MOC_INCLUDE("ExternalOutputController.h")
    Q_MOC_INCLUDE("MultiCorderController.h")
    Q_MOC_INCLUDE("MultiviewController.h")
    Q_MOC_INCLUDE("OverlayController.h")
    Q_MOC_INCLUDE("MediaController.h")
    Q_MOC_INCLUDE("MediaPackController.h")
    Q_MOC_INCLUDE("MidiController.h")
    Q_MOC_INCLUDE("MissingMediaController.h")
    Q_MOC_INCLUDE("OutputHealth.h")
    Q_MOC_INCLUDE("PerformanceStats.h")
    Q_MOC_INCLUDE("PerformanceTestController.h")
    Q_MOC_INCLUDE("ComputerImpact.h")
    Q_MOC_INCLUDE("ProgramLoudness.h")
    Q_MOC_INCLUDE("ColorPickerController.h")
    Q_MOC_INCLUDE("PlaylistController.h")
    Q_MOC_INCLUDE("RundownController.h")
    Q_MOC_INCLUDE("SmartTabModel.h")
    Q_MOC_INCLUDE("StreamConnectionTest.h")
    Q_MOC_INCLUDE("ShortcutController.h")
    Q_MOC_INCLUDE("PresetLinkController.h")
    Q_MOC_INCLUDE("PresetsController.h")
    Q_MOC_INCLUDE("PluginRegistry.h")
    Q_MOC_INCLUDE("ExternalPluginsController.h")
    Q_MOC_INCLUDE("PluginStoreController.h")
    Q_MOC_INCLUDE("RecordingController.h")
    Q_MOC_INCLUDE("ReplayController.h")
    Q_MOC_INCLUDE("SampleRateController.h")
    Q_MOC_INCLUDE("DraftPreviewController.h")
    Q_MOC_INCLUDE("NdiDiscoveryController.h")
    Q_MOC_INCLUDE("SlideConversionController.h")
    Q_MOC_INCLUDE("StreamingController.h")
    Q_MOC_INCLUDE("SwitcherController.h")
    Q_MOC_INCLUDE("TourController.h")
    Q_MOC_INCLUDE("TrainingMode.h")
    Q_MOC_INCLUDE("TransitionsController.h")
    Q_MOC_INCLUDE("WorkspaceController.h")
    Q_MOC_INCLUDE("WebhookController.h")

    Q_PROPERTY(QString projectName READ projectName NOTIFY projectChanged)
    Q_PROPERTY(QString projectDescription READ projectDescription NOTIFY projectChanged)
    Q_PROPERTY(QString formatLabel READ formatLabel NOTIFY formatLabelChanged)
    Q_PROPERTY(QString engineName READ engineName NOTIFY languageChanged)
    Q_PROPERTY(fourclip::LanguageController *language READ language CONSTANT)
    Q_PROPERTY(fourclip::AppPreferencesController *preferences READ preferences CONSTANT)

    Q_PROPERTY(fourclip::InputModel *inputs READ inputs CONSTANT)
    Q_PROPERTY(fourclip::InputFilterModel *visibleInputs READ visibleInputs CONSTANT)
    Q_PROPERTY(fourclip::GroupModel *groups READ groups CONSTANT)
    Q_PROPERTY(fourclip::AudioModel *audio READ audio CONSTANT)

    Q_PROPERTY(fourclip::InputsController *inputLibrary READ inputLibrary CONSTANT)
    Q_PROPERTY(fourclip::FileDropController *fileDrop READ fileDrop CONSTANT)
    Q_PROPERTY(fourclip::GroupsController *groupLibrary READ groupLibrary CONSTANT)
    Q_PROPERTY(fourclip::SwitcherController *switcher READ switcher CONSTANT)
    Q_PROPERTY(fourclip::TransitionsController *transitions READ transitions CONSTANT)
    Q_PROPERTY(fourclip::OverlayController *overlays READ overlays CONSTANT)
    Q_PROPERTY(fourclip::OutputController *output READ output CONSTANT)
    Q_PROPERTY(fourclip::MultiCorderController *multiCorder READ multiCorder CONSTANT)
    Q_PROPERTY(fourclip::ReplayController *replay READ replay CONSTANT)
    Q_PROPERTY(fourclip::DraftPreviewController *draftPreview READ draftPreview CONSTANT)
    Q_PROPERTY(fourclip::NdiDiscoveryController *ndiSources READ ndiSources CONSTANT)
    Q_PROPERTY(fourclip::SlideConversionController *slideConversion READ slideConversion CONSTANT)
    Q_PROPERTY(fourclip::BrowserController *browser READ browser CONSTANT)
    Q_PROPERTY(fourclip::BrowserInteractionController *browserInteraction READ browserInteraction CONSTANT)
    Q_PROPERTY(fourclip::CloudSettingsController *cloudSettings READ cloudSettings CONSTANT)
    Q_PROPERTY(fourclip::CloudUploadController *cloudUpload READ cloudUpload CONSTANT)
    Q_PROPERTY(fourclip::UpdateController *updates READ updates CONSTANT)
    Q_PROPERTY(fourclip::ExternalOutputController *externalOutputs READ externalOutputs CONSTANT)
    Q_PROPERTY(fourclip::MultiviewController *multiview READ multiview CONSTANT)
    Q_PROPERTY(fourclip::StreamingController *streaming READ streaming CONSTANT)
    Q_PROPERTY(fourclip::RecordingController *recording READ recording CONSTANT)
    Q_PROPERTY(fourclip::AudioSettingsController *audioSettings READ audioSettings CONSTANT)
    Q_PROPERTY(fourclip::AudioRouting *audioRouting READ audioRouting CONSTANT)
    // Criar, editar e remover canais do mixer; escuta de aparelhos e avisos do popover do canal.
    Q_PROPERTY(fourclip::AudioChannelsController *audioChannels READ audioChannels CONSTANT)
    Q_PROPERTY(fourclip::AudioInputProbe *audioInputs READ audioInputs CONSTANT)
    Q_PROPERTY(fourclip::AudioChannelChecks *audioChannelChecks READ audioChannelChecks CONSTANT)
    // Som dos inputs: "som no ar" e faixas do mixer (inputSound); volume, modo e filtro (inputAudio).
    Q_PROPERTY(fourclip::InputAudioState *inputSound READ inputSound CONSTANT)
    Q_PROPERTY(fourclip::InputAudioController *inputAudio READ inputAudio CONSTANT)
    // "Som neste computador" (o botão Aqui do Master): deste computador, nunca do preset.
    Q_PROPERTY(fourclip::ComputerOutputController *computerOutput READ computerOutput CONSTANT)
    // Quais destinos de transmissão e a gravação usam cada bus (Configurações › Áudio).
    Q_PROPERTY(fourclip::BusOutputUse *busOutputUse READ busOutputUse CONSTANT)
    Q_PROPERTY(fourclip::HeadphonesSolo *headphonesSolo READ headphonesSolo CONSTANT)
    Q_PROPERTY(fourclip::SampleRateController *sampleRate READ sampleRate CONSTANT)
    Q_PROPERTY(fourclip::VideoSettingsController *videoSettings READ videoSettings CONSTANT)
    Q_PROPERTY(fourclip::PerformanceStats *stats READ stats CONSTANT)
    // Configurações › Vídeo: teste de desempenho e impacto no computador.
    Q_PROPERTY(fourclip::PerformanceTestController *performanceTest READ performanceTest CONSTANT)
    Q_PROPERTY(fourclip::ComputerImpact *computerImpact READ computerImpact CONSTANT)
    Q_PROPERTY(fourclip::OutputHealth *health READ health CONSTANT)
    Q_PROPERTY(fourclip::ProgramLoudness *loudness READ loudness CONSTANT)
    Q_PROPERTY(fourclip::MediaController *media READ media CONSTANT)
    Q_PROPERTY(fourclip::RundownController *rundown READ rundown CONSTANT)
    Q_PROPERTY(fourclip::PlaylistController *playlist READ playlist CONSTANT)
    Q_PROPERTY(fourclip::SmartTabModel *smartTabs READ smartTabs CONSTANT)
    Q_PROPERTY(fourclip::ColorPickerController *colorPicker READ colorPicker CONSTANT)
    Q_PROPERTY(fourclip::StreamConnectionTest *streamTest READ streamTest CONSTANT)
    Q_PROPERTY(fourclip::WorkspaceController *workspace READ workspace CONSTANT)
    Q_PROPERTY(fourclip::ShortcutController *shortcuts READ shortcuts CONSTANT)
    Q_PROPERTY(fourclip::MidiController *midi READ midi CONSTANT)
    Q_PROPERTY(fourclip::PresetsController *presets READ presets CONSTANT)
    Q_PROPERTY(fourclip::PresetLinkController *presetLink READ presetLink CONSTANT)
    Q_PROPERTY(fourclip::MissingMediaController *missingMedia READ missingMedia CONSTANT)
    Q_PROPERTY(fourclip::MediaPackController *mediaPack READ mediaPack CONSTANT)
    Q_PROPERTY(fourclip::PluginRegistry *plugins READ plugins CONSTANT)
    Q_PROPERTY(fourclip::ExternalPluginsController *externalPlugins READ externalPlugins CONSTANT)
    Q_PROPERTY(fourclip::PluginStoreController *pluginStore READ pluginStore CONSTANT)
    Q_PROPERTY(fourclip::DisplayHost *displays READ displays CONSTANT)
    Q_PROPERTY(fourclip::ThumbnailHost *thumbnails READ thumbnails CONSTANT)
    Q_PROPERTY(fourclip::ApiController *api READ api CONSTANT)
    Q_PROPERTY(fourclip::WebhookController *webhooks READ webhooks CONSTANT)
    Q_PROPERTY(fourclip::OnboardingController *onboarding READ onboarding CONSTANT)
    Q_PROPERTY(fourclip::TourController *tour READ tour CONSTANT)
    Q_PROPERTY(fourclip::TrainingMode *training READ training CONSTANT)
    Q_PROPERTY(fourclip::AssistantController *assistant READ assistant CONSTANT)
    Q_PROPERTY(fourclip::AssistantSettingsController *assistantSettings READ assistantSettings CONSTANT)
    Q_PROPERTY(fourclip::LicenseController *license READ license CONSTANT)

    // Última falha informada pelo motor (vazio quando não há). O operador fecha o aviso.
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    // Aviso curto que não é falha ("Replay salvo: arquivo.mp4"); some sozinho na tela.
    Q_PROPERTY(QString notice READ notice NOTIFY noticeChanged)

    // Aba atual (chave da aba; vazio = "Todos") e texto da busca da grade.
    Q_PROPERTY(QString currentGroup READ currentGroup WRITE setCurrentGroup NOTIFY currentGroupChanged)
    // A aba atual quando é do operador; vazio em "Todos" e nas abas inteligentes (que não
    // recebem inputs): é para onde vai o input novo e qual aba "Gerenciar abas" abre.
    Q_PROPERTY(QString currentUserGroup READ currentUserGroup NOTIFY currentGroupChanged)
    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)

public:
    explicit AppController(Engine *engine, QObject *parent = nullptr);
    ~AppController() override;

    // Ponte do singleton QML: o main() cria o controlador e registra a instância
    // antes de carregar o QML. O QML nunca é dono dela.
    static AppController *create(QQmlEngine *qmlEngine, QJSEngine *jsEngine);
    static void setInstance(AppController *instance);

    // As preferências deste computador (QSettings; com FOURCLIP_SETTINGS=arquivo.ini, nele). O main
    // lê a taxa de amostragem antes de existir o AppController.
    static QSettings *createSettings(QObject *parent = nullptr);

    void openProject(const Project &project);
    // O projeto como está agora (para salvar o preset): modelos + estado do switcher.
    Project currentProject() const;
    // Troca nome e descrição sem recarregar o motor (depois de "Salvar como").
    void renameProject(const QString &name, const QString &description);

    QString projectName() const { return m_projectName; }
    QString projectDescription() const { return m_projectDescription; }
    QString formatLabel() const;
    QString engineName() const;

    InputModel *inputs() const { return m_inputs; }
    InputFilterModel *visibleInputs() const { return m_visibleInputs; }
    GroupModel *groups() const { return m_groups; }
    AudioModel *audio() const { return m_audio; }

    InputsController *inputLibrary() const { return m_inputLibrary; }
    FileDropController *fileDrop() const { return m_fileDrop; }
    GroupsController *groupLibrary() const { return m_groupLibrary; }
    LanguageController *language() const { return m_language; }
    AppPreferencesController *preferences() const { return m_preferences; }
    SwitcherController *switcher() const { return m_switcher; }
    TransitionsController *transitions() const { return m_transitions; }
    OverlayController *overlays() const { return m_overlays; }
    OutputController *output() const { return m_output; }
    MultiCorderController *multiCorder() const { return m_multiCorder; }
    ReplayController *replay() const { return m_replay; }
    DraftPreviewController *draftPreview() const { return m_draftPreview; }
    NdiDiscoveryController *ndiSources() const { return m_ndiSources; }
    SlideConversionController *slideConversion() const { return m_slideConversion; }
    BrowserController *browser() const { return m_browser; }
    BrowserInteractionController *browserInteraction() const { return m_browserInteraction; }
    CloudSettingsController *cloudSettings() const { return m_cloudSettings; }
    CloudUploadController *cloudUpload() const { return m_cloudUpload; }
    UpdateController *updates() const { return m_updates; }
    ExternalOutputController *externalOutputs() const { return m_externalOutputs; }
    MultiviewController *multiview() const { return m_multiview; }
    StreamingController *streaming() const { return m_streaming; }
    RecordingController *recording() const { return m_recording; }
    AudioSettingsController *audioSettings() const { return m_audioSettings; }
    AudioRouting *audioRouting() const { return m_audioRouting; }
    AudioChannelsController *audioChannels() const { return m_audioChannels; }
    AudioInputProbe *audioInputs() const { return m_audioInputs; }
    AudioChannelChecks *audioChannelChecks() const { return m_audioChannelChecks; }
    InputAudioState *inputSound() const { return m_inputSound; }
    InputAudioController *inputAudio() const { return m_inputAudio; }
    ComputerOutputController *computerOutput() const { return m_computerOutput; }
    BusOutputUse *busOutputUse() const { return m_busOutputUse; }
    HeadphonesSolo *headphonesSolo() const { return m_headphonesSolo; }
    SampleRateController *sampleRate() const { return m_sampleRate; }
    VideoSettingsController *videoSettings() const { return m_videoSettings; }
    PerformanceStats *stats() const { return m_stats; }
    PerformanceTestController *performanceTest() const { return m_performanceTest; }
    ComputerImpact *computerImpact() const { return m_computerImpact; }
    OutputHealth *health() const { return m_health; }
    ProgramLoudness *loudness() const { return m_loudness; }
    MediaController *media() const { return m_media; }
    RundownController *rundown() const { return m_rundown; }
    PlaylistController *playlist() const { return m_playlist; }
    SmartTabModel *smartTabs() const { return m_smartTabs; }
    ColorPickerController *colorPicker() const { return m_colorPicker; }
    StreamConnectionTest *streamTest() const { return m_streamTest; }
    WorkspaceController *workspace() const { return m_workspace; }
    ShortcutController *shortcuts() const { return m_shortcuts; }
    MidiController *midi() const { return m_midi; }
    PresetsController *presets() const { return m_presets; }
    PresetLinkController *presetLink() const { return m_presetLink; }
    MissingMediaController *missingMedia() const { return m_missingMedia; }
    MediaPackController *mediaPack() const { return m_mediaPack; }
    PluginRegistry *plugins() const { return m_plugins; }
    ExternalPluginsController *externalPlugins() const { return m_externalPlugins; }
    PluginStoreController *pluginStore() const { return m_pluginStore; }
    DisplayHost *displays() const { return m_displays; }
    ThumbnailHost *thumbnails() const { return m_thumbnails; }
    ApiController *api() const { return m_api; }
    WebhookController *webhooks() const { return m_webhooks; }
    OnboardingController *onboarding() const { return m_onboarding; }
    TourController *tour() const { return m_tour; }
    TrainingMode *training() const { return m_training; }
    AssistantController *assistant() const { return m_assistant; }
    AssistantSettingsController *assistantSettings() const { return m_assistantSettings; }
    LicenseController *license() const { return m_license; }

    QString lastError() const { return m_lastError; }
    void showError(const QString &message);
    Q_INVOKABLE void dismissError();
    QString notice() const { return m_notice; }
    void showNotice(const QString &message);
    Q_INVOKABLE void dismissNotice();

    QString currentGroup() const;
    QString currentUserGroup() const;
    void setCurrentGroup(const QString &groupKey);
    QString searchText() const { return m_searchText; }
    void setSearchText(const QString &text);

signals:
    void projectChanged();
    // Um preset foi aberto (openProject); renomear só emite projectChanged.
    void projectOpened();
    void formatLabelChanged();
    void currentGroupChanged();
    void searchTextChanged();
    void lastErrorChanged();
    void noticeChanged();
    void languageChanged();

private:
    void createExternalOutputs(Engine *engine);
    void createPlugins(Engine *engine);
    void createInstalledPlugins();
    void createWebhooks(Engine *engine);
    void createApi();
    void createAssistant();
    void createCloudUpload(Engine *engine);
    void createUpdates();
    void createPreferences();
    void createPerformanceTest(Engine *engine);
    void createMidi();
    void createAudio(Engine *engine);
    void createAudioChannels(Engine *engine);
    void createInputAudio(Engine *engine);
    void createComputerOutput(Engine *engine);
    void createPresetMedia(Engine *engine);
    void createInputSources(Engine *engine);
    void createOnboarding();
    void createLicense();
    void createTrainingMode();
    QList<InputId> inputsOnAir() const;
    QList<InputId> inputsLive() const;

    QPointer<Engine> m_engine;

    InputModel *m_inputs = nullptr;
    InputFilterModel *m_visibleInputs = nullptr;
    GroupModel *m_groups = nullptr;
    AudioModel *m_audio = nullptr;

    TransitionsController *m_transitions = nullptr;
    StingerPreload *m_stingerPreload = nullptr;
    SwitcherController *m_switcher = nullptr;
    OverlayController *m_overlays = nullptr;
    std::unique_ptr<SecretStore> m_secrets;
    // Antes das saídas: transmissão e gravação resolvem a mixagem efetiva por ele.
    AudioSettingsController *m_audioSettings = nullptr;
    StreamingController *m_streaming = nullptr;
    RecordingController *m_recording = nullptr;
    OutputController *m_output = nullptr;
    MultiCorderController *m_multiCorder = nullptr;
    ReplayController *m_replay = nullptr;
    DraftPreviewController *m_draftPreview = nullptr;
    BrowserController *m_browser = nullptr;
    BrowserInteractionController *m_browserInteraction = nullptr;
    std::unique_ptr<CloudClock> m_cloudClock;
    CloudSettingsController *m_cloudSettings = nullptr;
    CloudUploadController *m_cloudUpload = nullptr;
    UpdateController *m_updates = nullptr;
    ScreenList *m_screens = nullptr;
    ExternalOutputController *m_externalOutputs = nullptr;
    MultiviewController *m_multiview = nullptr;
    PerformanceStats *m_stats = nullptr;
    PerformanceTestController *m_performanceTest = nullptr;
    ComputerImpact *m_computerImpact = nullptr;
    InputsController *m_inputLibrary = nullptr;
    FileDropController *m_fileDrop = nullptr;
    std::unique_ptr<InputSecrets> m_inputSecrets;
    InputSignalWatch *m_inputSignals = nullptr;
    NdiDiscoveryController *m_ndiSources = nullptr;
    SlideConversionController *m_slideConversion = nullptr;
    TriggerController *m_triggers = nullptr;
    GroupsController *m_groupLibrary = nullptr;
    OutputHealth *m_health = nullptr;
    ProgramLoudness *m_loudness = nullptr;
    MediaController *m_media = nullptr;
    RundownController *m_rundown = nullptr;
    PlaylistController *m_playlist = nullptr;
    SmartTabModel *m_smartTabs = nullptr;
    CurrentTabController *m_currentTab = nullptr;
    ColorPickerController *m_colorPicker = nullptr;
    StreamConnectionTest *m_streamTest = nullptr;
    WorkspaceController *m_workspace = nullptr;
    QSettings *m_settings = nullptr;
    PresetsController *m_presets = nullptr;
    PresetLinkController *m_presetLink = nullptr;
    MissingMediaController *m_missingMedia = nullptr;
    MediaPackController *m_mediaPack = nullptr;
    PluginRegistry *m_plugins = nullptr;
    std::unique_ptr<PluginRundownCues> m_rundownCues; // solto do m_rundown no ~AppController
    ExternalPluginsController *m_externalPlugins = nullptr;
    PluginStoreController *m_pluginStore = nullptr;
    LanguageController *m_language = nullptr;
    ShortcutRunner *m_shortcutRunner = nullptr;
    ShortcutController *m_shortcuts = nullptr;
    std::unique_ptr<MidiInput> m_midiInput;
    MidiController *m_midi = nullptr;
    DisplayHost *m_displays = nullptr;
    ThumbnailHost *m_thumbnails = nullptr;
    ApiController *m_api = nullptr;
    AssistantSettingsController *m_assistantSettings = nullptr;
    AssistantController *m_assistant = nullptr;
    std::unique_ptr<WebhookScheduler> m_webhookScheduler;
    WebhookEventSource *m_webhookEvents = nullptr;
    WebhookController *m_webhooks = nullptr;
    AudioRouting *m_audioRouting = nullptr;
    AudioInputWatch *m_audioInputWatch = nullptr;
    AudioChannelsController *m_audioChannels = nullptr;
    AudioInputProbe *m_audioInputs = nullptr;
    AudioChannelChecks *m_audioChannelChecks = nullptr;
    InputAudioState *m_inputSound = nullptr;
    InputAudioController *m_inputAudio = nullptr;
    ComputerOutputController *m_computerOutput = nullptr;
    BusOutputUse *m_busOutputUse = nullptr;
    HeadphonesSolo *m_headphonesSolo = nullptr;
    InputMeterFeed *m_inputMeters = nullptr; // níveis por input, para o multiview e quem vier
    SampleRateController *m_sampleRate = nullptr;
    VideoSettingsController *m_videoSettings = nullptr;
    OnAirWatch *m_onAir = nullptr;
    std::unique_ptr<SleepInhibitor> m_sleepInhibitor;
    std::unique_ptr<SystemColorScheme> m_colorScheme;
    AppPreferencesController *m_preferences = nullptr;
    TrainingMode *m_training = nullptr;
    OnboardingController *m_onboarding = nullptr;
    TourController *m_tour = nullptr;
    std::unique_ptr<LicenseStorage> m_licenseStorage;
    std::unique_ptr<LicenseServer> m_licenseServer;
    LicenseController *m_license = nullptr;

    QString m_projectName;
    QString m_projectDescription;
    QString m_searchText;
    QString m_lastError;
    QString m_notice;
};

} // namespace fourclip
