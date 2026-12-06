cmake_minimum_required(VERSION 3.21)

project(4clip
    VERSION 0.3.2
    DESCRIPTION "Switcher de vídeo ao vivo para igrejas"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(FOURCLIP_BUILD_TESTS "Compilar os testes automatizados" ON)
option(FOURCLIP_WARNINGS_AS_ERRORS "Tratar avisos do compilador como erro (use no CI)" OFF)
option(FOURCLIP_WITH_LIBOBS "Usar a libobs como motor de vídeo (precisa de tools/fetch-libobs.sh)" OFF)
# Fonte de navegador (input Navegador e páginas de plugin) com o obs-browser e o Chromium
# Embedded Framework do OBS.app: uns 260 MB a mais no pacote. Só vale com FOURCLIP_WITH_LIBOBS.
# Desligar numa pasta de build que já tinha o navegador tira os arquivos do .app no próximo link.
option(FOURCLIP_WITH_BROWSER "Levar a fonte de navegador (obs-browser + CEF, ~260 MB) no 4clip.app" ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Quick QuickControls2 Pdf LinguistTools)
# API (etapa 5): WebSocket e HTTP na rede local.
find_package(Qt6 6.8 REQUIRED COMPONENTS Network WebSockets HttpServer)
# Envio para a nuvem: leitura e resumo dos pedaços fora da thread da interface; OAuth do Google.
find_package(Qt6 6.8 REQUIRED COMPONENTS Concurrent NetworkAuth)
# Saídas físicas dos buses e dos fones (QAudioSink, src/platform/QtAudioSink).
find_package(Qt6 6.8 REQUIRED COMPONENTS Multimedia)
# QRhi (rhi/qrhi.h) para a miniatura reaproveitar a textura de GPU (src/display/ThumbnailTexture):
# API do Qt com compatibilidade limitada, por isso no módulo privado. Desde o Qt 6.9 ele é um
# pacote à parte; no 6.8 vem com o Gui. Só o básico do QRhi é usado (criar textura, enviar imagem).
set(QT_NO_PRIVATE_MODULE_WARNING ON)
find_package(Qt6 6.8 QUIET COMPONENTS GuiPrivate)
# Módulos do Qt que vão no pacote, por repositório do Qt ("repo:Módulo…"): a licença de cada um e
# os terceiros dentro dele saem do SBOM do repositório no THIRD-PARTY-NOTICES.txt
# (cmake/ThirdPartyNotices.cmake). Ao acrescentar um find_package(Qt6 ...) aqui ou mais abaixo
# (RemoteObjects), acrescente o módulo nesta lista. Svg: o plugin de imagem SVG do Qt Quick.
set(FOURCLIP_QT_NOTICE_MODULES
    "qtbase:Core Gui Network Concurrent"
    "qtdeclarative:Qml Quick QuickControls2"
    "qtsvg:Svg"
    "qtpdf:Pdf"
    "qtmultimedia:Multimedia"
    "qtwebsockets:WebSockets"
    "qthttpserver:HttpServer"
    "qtnetworkauth:NetworkAuth"
    "qtremoteobjects:RemoteObjects")
# Identidade do 4clip como app desktop no Google (Drive). Vazio: o Drive aparece desligado, a não
# ser que as variáveis de ambiente de mesmo nome existam ao rodar.
set(FOURCLIP_GOOGLE_CLIENT_ID "" CACHE STRING "Client ID OAuth do Google (app desktop) para o envio ao Drive")
set(FOURCLIP_GOOGLE_CLIENT_SECRET "" CACHE STRING "Client secret do app desktop do Google (opcional)")
# Assinatura (docs/LICENCA-DESENHO.md). Sem chave pública o 4clip não confere licença nenhuma:
# builds de desenvolvimento e de quem compila o código. O build oficial passa a chave do servidor
# ("id=base64;próximo-id=base64") e o endereço do 4clip-conta.
set(FOURCLIP_LICENSE_PUBLIC_KEYS "" CACHE STRING "Chaves públicas Ed25519 das licenças: id=base64;id2=base64")
set(FOURCLIP_LICENSE_SERVER_URL "" CACHE STRING "Endereço do 4clip-conta (conta, assinatura e licenças)")
qt_standard_project_setup(REQUIRES 6.8 I18N_SOURCE_LANGUAGE pt_BR)

include(cmake/FourclipCompilerOptions.cmake)

# ---------------------------------------------------------------------------
# fourclipui: biblioteca estática com todo o C++ (domínio, motor, modelos,
# controladores) e a interface QML. O app e os testes linkam nela.
# ---------------------------------------------------------------------------
qt_add_library(fourclipui STATIC)

set_source_files_properties(qml/Theme.qml qml/ModalState.qml qml/TourTargets.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(fourclipui
    URI FourclipUi
    VERSION 1.0
    # A pasta precisa terminar no nome do módulo para o qmllint funcionar.
    OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/FourclipUi
    QML_FILES
        qml/Main.qml
        qml/Theme.qml
        qml/ThemePalette.qml
        qml/DarkPalette.qml
        qml/LightPalette.qml
        qml/TButton.qml
        qml/TFader.qml
        qml/UpdateChip.qml
        qml/UpdateDialog.qml
        qml/UpdateDialogActions.qml
        qml/UpdateHost.qml
        qml/UpdateNote.qml
        qml/UpdateNotes.qml
        qml/UpdateTexts.qml
        qml/ScreenOutputMenu.qml
        qml/SettingsAboutPage.qml
        qml/TopBar.qml
        qml/BrandMark.qml
        qml/AboutWindow.qml
        qml/AppMenuBar.qml
        qml/MacMenuBar.qml
        qml/SystemMenu.qml
        qml/VideoView.qml
        qml/ProgramComposite.qml
        qml/MonitorPanel.qml
        qml/TransitionPanel.qml
        qml/TransitionTile.qml
        qml/TransitionKindChoice.qml
        qml/TransitionSpecFields.qml
        qml/TransitionFileField.qml
        qml/StingerFields.qml
        qml/TransitionsPage.qml
        qml/InputTransitionField.qml
        qml/AudioMeter.qml
        qml/AudioChannelFooter.qml
        qml/AudioChannelNameField.qml
        qml/AudioChannelPopover.qml
        qml/AudioChannelPopoverBody.qml
        qml/AudioChannelPopoverHeader.qml
        qml/AudioChannelRoutingChoice.qml
        qml/AudioChannelWarnings.qml
        qml/AudioInputPicker.qml
        qml/AudioInputRow.qml
        qml/AudioInputStatus.qml
        qml/AudioInputsChoice.qml
        qml/AudioMixer.qml
        qml/AudioPermissionNotice.qml
        qml/ChannelStrip.qml
        qml/ChannelStripHeader.qml
        qml/ChannelStripMenu.qml
        qml/MixerHeader.qml
        qml/ComputerOutputButton.qml
        qml/ComputerOutputCard.qml
        qml/ComputerOutputFields.qml
        qml/ComputerOutputPopover.qml
        qml/InputCardMuteButton.qml
        qml/InputCardNumber.qml
        qml/InputCardSoundMeter.qml
        qml/InputFilterButton.qml
        qml/InputSoundModeChoice.qml
        qml/InputSoundPopover.qml
        qml/InputStrip.qml
        qml/InputStripHeader.qml
        qml/InputStripMenu.qml
        qml/MixerGroup.qml
        qml/MixerMaster.qml
        qml/MixerScroll.qml
        qml/ChromaKeyPicker.qml
        qml/ChannelBuses.qml
        qml/ChannelBusesMenu.qml
        qml/InputsPanel.qml
        qml/GroupTabs.qml
        qml/InputCard.qml
        qml/FooterBar.qml
        qml/MultiviewCell.qml
        qml/MultiviewClock.qml
        qml/MultiviewEditor.qml
        qml/MultiviewGrid.qml
        qml/MultiviewOptions.qml
        qml/OutputLabels.qml
        qml/OutputRow.qml
        qml/OutputStatus.qml
        qml/OutputTable.qml
        qml/OutputVideo.qml
        qml/OutputWindow.qml
        qml/OutputsPage.qml
        qml/NdiBandwidthChoice.qml
        qml/NdiForm.qml
        qml/NdiInstallHint.qml
        qml/NdiRadioMark.qml
        qml/NdiSourceList.qml
        qml/NdiSourceRow.qml
        qml/ErrorBanner.qml
        qml/CardFrame.qml
        qml/TTextField.qml
        qml/TComboBox.qml
        qml/TSwitch.qml
        qml/TSwitchRow.qml
        qml/FormField.qml
        qml/FormSection.qml
        qml/InputDraftState.qml
        qml/DeviceForm.qml
        qml/CameraFormatFields.qml
        qml/MediaFileForm.qml
        qml/SlideForm.qml
        qml/SlideLayoutChoice.qml
        qml/InputForm.qml
        qml/StreamForm.qml
        qml/BrowserForm.qml
        qml/BrowserInteractWindow.qml
        qml/BrowserPreviewInfo.qml
        qml/BrowserShortcuts.qml
        qml/BrowserSizeFields.qml
        qml/BrowserUrlField.qml
        qml/StreamListenAddressField.qml
        qml/StreamPassphraseField.qml
        qml/StreamSenderAddress.qml
        qml/StreamSignalStatus.qml
        qml/StreamSrtFields.qml
        qml/StreamUrlFields.qml
        qml/StreamRetryChoice.qml
        qml/DraftMediaControls.qml
        qml/DraftPreview.qml
        qml/InputKindRail.qml
        qml/AddInputCommonFields.qml
        qml/AddInputDialog.qml
        qml/AddInputFooter.qml
        qml/AddInputTour.qml
        qml/PropertiesPanel.qml
        qml/GroupChips.qml
        qml/ModalState.qml
        qml/ModalTracker.qml
        qml/PlaylistAddTarget.qml
        qml/PlaylistDock.qml
        qml/PlaylistDockCard.qml
        qml/PlaylistDockCompact.qml
        qml/PlaylistDockControls.qml
        qml/PlaylistDockTrack.qml
        qml/PlaylistForm.qml
        qml/PlaylistRow.qml
        qml/PlaylistItemMenu.qml
        qml/PlaylistMainButton.qml
        qml/PlaylistStatus.qml
        qml/InfoTip.qml
        qml/TTabBar.qml
        qml/TSliderRow.qml
        qml/TChoiceButton.qml
        qml/TriggerCard.qml
        qml/TriggerEditor.qml
        qml/ConfirmDialog.qml
        qml/DialogHeader.qml
        qml/PresetCard.qml
        qml/PresetLinkConnections.qml
        qml/PresetContents.qml
        qml/PresetPartNotice.qml
        qml/PresetSaveDialog.qml
        qml/PresetsFooter.qml
        qml/PresetSectionLabel.qml
        qml/PresetStartButton.qml
        qml/PresetTemplateSection.qml
        qml/PresetsHome.qml
        qml/PresetsStart.qml
        qml/SettingsDialog.qml
        qml/SettingsGeneralPage.qml
        qml/LocateResultNote.qml
        qml/MediaFolderField.qml
        qml/MediaPackProgress.qml
        qml/MediaPackRow.qml
        qml/MissingFileNotice.qml
        qml/SettingsNav.qml
        qml/SettingsCard.qml
        qml/SettingsPageHeader.qml
        qml/AudioSettingsPage.qml
        qml/AudioDevicesCard.qml
        qml/AudioMasterCard.qml
        qml/AudioBusesCard.qml
        qml/AudioBusRow.qml
        qml/AudioOutputCombo.qml
        qml/AudioMixCombo.qml
        qml/AudioRoutingCard.qml
        qml/AudioRoutingHeader.qml
        qml/AudioRoutingRow.qml
        qml/VideoColorField.qml
        qml/VideoSettingsPage.qml
        qml/VideoPerformancePanel.qml
        qml/ComputerImpactCard.qml
        qml/PerformanceTestCard.qml
        qml/VideoProcessingCard.qml
        qml/WarningNote.qml
        qml/LineIcon.qml
        qml/OnboardingConnections.qml
        qml/OnboardingLayer.qml
        qml/PresetShortcuts.qml
        qml/TourActionBox.qml
        qml/TourActionNote.qml
        qml/TourDialogHint.qml
        qml/TourCard.qml
        qml/TourCutout.qml
        qml/TourOverlay.qml
        qml/TourRing.qml
        qml/TourSpotlight.qml
        qml/TourStepTexts.qml
        qml/TourTarget.qml
        qml/TourTargets.qml
        qml/TrainingBand.qml
        qml/WelcomeArt.qml
        qml/WelcomeArtBroadcast.qml
        qml/WelcomeArtFlow.qml
        qml/WelcomeArtFrame.qml
        qml/WelcomeArtLabel.qml
        qml/WelcomeArtPieces.qml
        qml/WelcomeArtRemote.qml
        qml/WelcomeArtSwitcher.qml
        qml/WelcomeArtTile.qml
        qml/WelcomeDialog.qml
        qml/WelcomeFooter.qml
        qml/WelcomeHeader.qml
        qml/WelcomeSlideText.qml
        qml/WelcomeSlideTexts.qml
        qml/ApiSettingsPage.qml
        qml/AssistantIcon.qml
        qml/AssistantMessageView.qml
        qml/AssistantRail.qml
        qml/AssistantSettingsPage.qml
        qml/AssistantWindow.qml
        qml/LicenseBanner.qml
        qml/LicenseGateActions.qml
        qml/LicenseGateFooter.qml
        qml/LicenseGateScreen.qml
        qml/LicenseLoginCode.qml
        qml/LicenseBrandPanel.qml
        qml/LicenseSettingsPage.qml
        qml/LicenseTexts.qml
        qml/StatusBanners.qml
        qml/ApiCard.qml
        qml/ApiAddressField.qml
        qml/ApiWebSocketCard.qml
        qml/ApiHttpCard.qml
        qml/ApiObsWebSocketCard.qml
        qml/ApiPortField.qml
        qml/ApiTokenField.qml
        qml/ApiClientsCard.qml
        qml/ApiPermissionsCard.qml
        qml/TCheckBox.qml
        qml/ApiTokenRow.qml
        qml/ApiPermissionLabels.qml
        qml/ApiNewTokenDialog.qml
        qml/ApiPairingCard.qml
        qml/WebhooksPage.qml
        qml/WebhookList.qml
        qml/WebhookRow.qml
        qml/WebhookRowSummary.qml
        qml/WebhookCodeChip.qml
        qml/WebhookDeliveriesCard.qml
        qml/WebhookDeliveryTable.qml
        qml/WebhookDeliveryLine.qml
        qml/WebhookPayloadView.qml
        qml/WebhookPausedNotice.qml
        qml/WebhookCodeView.qml
        qml/WebhookDialog.qml
        qml/WebhookDraftState.qml
        qml/WebhookDestinationFields.qml
        qml/WebhookSecretField.qml
        qml/WebhookHeadersEditor.qml
        qml/WebhookEventPicker.qml
        qml/WebhookEventGroup.qml
        qml/WebhookEventRow.qml
        qml/WebhookRetryFields.qml
        qml/WebhookExamplePanel.qml
        qml/WebhookFormat.js
        qml/CaptureOpen.js
        qml/CopyButton.qml
        qml/StreamDestinationAdder.qml
        qml/StreamDestinationCard.qml
        qml/StreamEncodingFields.qml
        qml/StreamKeyField.qml
        qml/StreamQualityChoice.qml
        qml/StreamWatchUrlField.qml
        qml/StreamingPage.qml
        qml/StreamingUsage.qml
        qml/NoticeBanner.qml
        qml/CloudBandwidthField.qml
        qml/CloudConnectionTest.qml
        qml/CloudDriveFolderField.qml
        qml/CloudDriveForm.qml
        qml/CloudGoogleAccountRow.qml
        qml/CloudLocalCleanupField.qml
        qml/CloudPresetDestination.qml
        qml/CloudProgressBar.qml
        qml/CloudQueueRow.qml
        qml/CloudS3Form.qml
        qml/CloudSecretField.qml
        qml/RecordingCloudCard.qml
        qml/RecordingCloudQueueCard.qml
        qml/RecordingCloudRulesCard.qml
        qml/RecordingDiskCard.qml
        qml/RecordingDiskEstimate.qml
        qml/RecordingFileFields.qml
        qml/RecordingIsoCard.qml
        qml/RecordingIsoRow.qml
        qml/RecordingPage.qml
        qml/RecordingReplayCard.qml
        qml/RecordingSplitField.qml
        qml/StopConfirmations.qml
        qml/TabEditor.qml
        qml/TabIdentityFields.qml
        qml/TabMembers.qml
        qml/TabsList.qml
        qml/TabsPage.qml
        qml/FileDropArea.qml
        qml/InputGrid.qml
        qml/InputMissingFiles.qml
        qml/MonitorsArea.qml
        qml/SplitHandleBar.qml
        qml/TBarControl.qml
        qml/ControllerDeviceRow.qml
        qml/ControllersSection.qml
        qml/ShortcutEditor.qml
        qml/ShortcutRow.qml
        qml/ShortcutTargetField.qml
        qml/ShortcutsPage.qml
        qml/ShortcutsSheet.qml
        qml/InputCardActions.qml
        qml/InputCardBadges.qml
        qml/InputCardTransport.qml
        qml/InputCardMinimized.qml
        qml/InputCardPeek.qml
        qml/InputCardPointer.qml
        qml/InputSignalBadge.qml
        qml/LoudnessReadout.qml
        qml/MediaTransport.qml
        qml/OutputHealthBar.qml
        qml/PreviewBar.qml
        qml/ProgramBar.qml
        qml/ProgramStatusLine.qml
        qml/RundownPanel.qml
        qml/RundownAddMenu.qml
        qml/RundownAddCueRows.qml
        qml/RundownBlockClock.qml
        qml/RundownBlockEditor.qml
        qml/RundownBlockHeader.qml
        qml/RundownCard.qml
        qml/RundownCardChips.qml
        qml/RundownDragGhost.qml
        qml/RundownEditButton.qml
        qml/RundownEditorFrame.qml
        qml/RundownInlineEdit.qml
        qml/RundownItem.qml
        qml/RundownItemEditor.qml
        qml/RundownTimeField.qml
        qml/RundownToggle.qml
        qml/ImageTab.qml
        qml/LumaKeyCard.qml
        qml/PositionTab.qml
        qml/FrameFitChoice.qml
        qml/AudioTab.qml
        qml/LayersTab.qml
        qml/TriggersTab.qml
        qml/SlidesForm.qml
        qml/SlideConversionStatus.qml
        qml/IndeterminateBar.qml
        qml/SequenceControls.qml
        qml/PluginsPage.qml
        qml/ExternalPluginCard.qml
        qml/PluginBuiltinCard.qml
        qml/PluginSettingsLoader.qml
        qml/PluginDeveloperCard.qml
        qml/PluginInstallDialog.qml
        qml/PluginLogView.qml
        qml/PluginPermissionList.qml
        qml/PluginStatePill.qml
        qml/PluginStoreAddress.qml
        qml/PluginStoreBadge.qml
        qml/PluginStoreCard.qml
        qml/PluginStoreDetails.qml
        qml/PluginStoreFact.qml
        qml/PluginStoreFacts.qml
        qml/PluginStoreHowTo.qml
        qml/PluginStoreNotice.qml
        qml/ClockIcon.qml
        qml/InputKindIcon.qml
        qml/GearIcon.qml
        qml/PluginStoreScreenshots.qml
        qml/PluginStoreSection.qml
        qml/PluginsInstalledSection.qml
        qml/PluginWindows.qml
        qml/PluginCardActions.qml
        qml/PluginDraftControls.qml
        qml/PluginInputForm.qml
    SOURCES
        src/core/DemoProject.cpp
        src/core/DemoProject.h
        src/core/DraftPreview.cpp
        src/core/DraftPreview.h
        src/core/EventName.cpp
        src/core/EventName.h
        src/core/Input.h
        src/core/AudioChannel.cpp
        src/core/AudioChannel.h
        src/core/AudioChannelNames.cpp
        src/core/AudioChannelNames.h
        src/core/AudioDeviceNames.cpp
        src/core/AudioDeviceNames.h
        src/core/DeviceLabels.cpp
        src/core/DeviceLabels.h
        src/core/AudioSettings.cpp
        src/core/AudioSettings.h
        src/core/AudioMixes.cpp
        src/core/AudioMixes.h
        src/core/BrowserSource.cpp
        src/core/BrowserSource.h
        src/core/BrowserUrl.cpp
        src/core/BrowserUrl.h
        src/core/CameraResolution.cpp
        src/core/CameraResolution.h
        src/core/ImageAdjust.cpp
        src/core/ImageAdjust.h
        src/core/FormatMeasurement.cpp
        src/core/FormatMeasurement.h
        src/core/FrameColor.cpp
        src/core/FrameColor.h
        src/core/FrameFit.cpp
        src/core/FrameFit.h
        src/core/ImpactEstimate.cpp
        src/core/ImpactEstimate.h
        src/core/InputAudio.cpp
        src/core/InputAudio.h
        src/core/InputSound.cpp
        src/core/InputSound.h
        src/core/NdiSource.cpp
        src/core/NdiSource.h
        src/core/NdiSourceName.cpp
        src/core/NdiSourceName.h
        src/core/NetworkAudio.cpp
        src/core/NetworkAudio.h
        src/core/NewInputAudio.cpp
        src/core/NewInputAudio.h
        src/core/InputId.h
        src/core/InputLayer.cpp
        src/core/InputLayer.h
        src/core/InputSignal.cpp
        src/core/InputSignal.h
        src/core/InputReferences.cpp
        src/core/InputReferences.h
        src/core/LayerRules.cpp
        src/core/LayerRules.h
        src/core/PerformanceRating.cpp
        src/core/PerformanceRating.h
        src/core/PageInput.cpp
        src/core/PageInput.h
        src/core/Placement.cpp
        src/core/Placement.h
        src/core/Playlist.cpp
        src/core/Playlist.h
        src/core/PluginInput.cpp
        src/core/PluginInput.h
        src/core/QrCode.cpp
        src/core/QrCode.h
        src/core/QrCodewords.cpp
        src/core/QrCodewords.h
        src/core/QrPenalty.cpp
        src/core/QrPenalty.h
        src/core/WorkspaceLayout.cpp
        src/core/WorkspaceLayout.h
        src/core/TBar.cpp
        src/core/TBar.h
        src/core/Transition.cpp
        src/core/Transition.h
        src/core/TransitionButtons.cpp
        src/core/TransitionButtons.h
        src/core/TransitionEdit.cpp
        src/core/TransitionEdit.h
        src/core/TransitionFallback.cpp
        src/core/TransitionFallback.h
        src/core/Shortcut.cpp
        src/core/Shortcut.h
        src/core/SlideLayout.cpp
        src/core/SlideLayout.h
        src/core/SlideFiles.cpp
        src/core/SlideFiles.h
        src/core/SmartTabs.cpp
        src/core/SmartTabs.h
        src/core/Trigger.cpp
        src/core/Trigger.h
        src/core/VideoColor.cpp
        src/core/VideoColor.h
        src/core/VideoFormats.cpp
        src/core/VideoFormats.h
        src/core/VideoLoop.cpp
        src/core/VideoLoop.h
        src/core/VideoProcessing.cpp
        src/core/VideoProcessing.h
        src/core/GridReorder.cpp
        src/core/GridReorder.h
        src/core/LoudnessMeter.cpp
        src/core/LoudnessMeter.h
        src/core/PeakLimiter.cpp
        src/core/PeakLimiter.h
        src/core/MidiMessage.cpp
        src/core/MidiMessage.h
        src/core/MidiPressDetector.cpp
        src/core/MidiPressDetector.h
        src/core/RundownEditor.cpp
        src/core/RundownEditor.h
        src/core/RundownTime.cpp
        src/core/RundownTime.h
        src/core/RundownTimeline.cpp
        src/core/RundownTimeline.h
        src/core/Rundown.cpp
        src/core/OverlayChannels.h
        src/core/Rundown.h
        src/core/MultiCorderSettings.cpp
        src/core/MultiCorderSettings.h
        src/core/RecordingSettings.cpp
        src/core/RecordingSettings.h
        src/core/StallTally.cpp
        src/core/StallTally.h
        src/core/StreamDestination.cpp
        src/core/StreamDestination.h
        src/core/OpenLink.cpp
        src/core/OpenLink.h
        src/core/StreamSettings.cpp
        src/core/StreamSettings.h
        src/core/StreamPlayback.cpp
        src/core/StreamPlayback.h
        src/core/StreamSource.cpp
        src/core/StreamSource.h
        src/core/SrtAddress.cpp
        src/core/SrtAddress.h
        src/core/StreamUrl.cpp
        src/core/StreamUrl.h
        src/platform/MemorySecretStore.h
        src/platform/MigratingSecretStore.cpp
        src/platform/MigratingSecretStore.h
        src/platform/AudioSinkPort.h
        src/platform/QtAudioSink.cpp
        src/platform/QtAudioSink.h
        src/platform/MicrophoneAccess.h
        src/platform/QtMicrophoneAccess.cpp
        src/platform/QtMicrophoneAccess.h
        src/platform/MidiInput.cpp
        src/platform/MidiInput.h
        src/platform/ComputerName.cpp
        src/platform/ComputerName.h
        src/platform/NetworkInterfaceName.cpp
        src/platform/NetworkInterfaceName.h
        src/platform/ServiceAnnouncer.cpp
        src/platform/ServiceAnnouncer.h
        src/platform/SecretEncoding.cpp
        src/platform/SecretEncoding.h
        src/platform/SecretStore.h
        src/platform/SleepInhibitor.cpp
        src/platform/SleepInhibitor.h
        src/platform/AppleScriptSlideConverter.cpp
        src/platform/AppleScriptSlideConverter.h
        src/platform/ConversionProcess.cpp
        src/platform/ConversionProcess.h
        src/platform/LibreOfficeSlideConverter.cpp
        src/platform/LibreOfficeSlideConverter.h
        src/platform/SlideConverter.cpp
        src/platform/SlideConverter.h
        src/platform/WindowsPowerPointSlideConverter.cpp
        src/platform/WindowsPowerPointSlideConverter.h
        src/platform/SystemColorScheme.cpp
        src/platform/SystemColorScheme.h
        src/platform/SystemSecretStore.cpp
        src/platform/SystemSecretStore.h
        src/platform/UrlSchemeRegistration.cpp
        src/platform/UrlSchemeRegistration.h
        src/core/MediaPaths.cpp
        src/core/MediaPaths.h
        src/core/MediaRelocation.cpp
        src/core/MediaRelocation.h
        src/core/MissingMedia.cpp
        src/core/MissingMedia.h
        src/core/Multiview.cpp
        src/core/Multiview.h
        src/core/OutputRouting.cpp
        src/core/OutputRouting.h
        src/core/OutputSettings.cpp
        src/core/OutputSettings.h
        src/core/OutputSource.cpp
        src/core/OutputSource.h
        src/core/PresetParts.cpp
        src/core/PresetParts.h
        src/core/ProgramScreenOutput.cpp
        src/core/ProgramScreenOutput.h
        src/core/ProjectSerializer.cpp
        src/core/ProjectSerializer.h
        src/core/ProjectTemplates.cpp
        src/core/ProjectTemplates.h
        src/core/templates/BasicTemplates.cpp
        src/core/templates/BasicTemplates.h
        src/core/templates/ChurchTemplate.cpp
        src/core/templates/ChurchTemplate.h
        src/core/templates/ConferenceTemplate.cpp
        src/core/templates/ConferenceTemplate.h
        src/core/templates/PodcastTemplate.cpp
        src/core/templates/PodcastTemplate.h
        src/core/templates/TemplateParts.cpp
        src/core/templates/TemplateParts.h
        src/core/templates/TemplateText.h
        src/core/templates/WeddingTemplate.cpp
        src/core/templates/WeddingTemplate.h
        src/core/TemplatePluginSlot.cpp
        src/core/TemplatePluginSlot.h
        src/core/TrainingProject.cpp
        src/core/TrainingProject.h
        src/presets/MediaCopier.cpp
        src/presets/MediaCopier.h
        src/presets/MediaPackJob.cpp
        src/presets/MediaPackJob.h
        src/presets/MediaPackPlan.cpp
        src/presets/MediaPackPlan.h
        src/presets/PresetFiles.cpp
        src/presets/PresetFiles.h
        src/presets/PresetHistory.cpp
        src/presets/PresetHistory.h
        src/core/DroppedFiles.cpp
        src/core/DroppedFiles.h
        src/core/InputCatalog.cpp
        src/core/InputCatalog.h
        src/core/InputDraft.cpp
        src/core/InputDraft.h
        src/core/InputKind.cpp
        src/core/InputKind.h
        src/core/Logging.cpp
        src/core/MediaItem.cpp
        src/core/MediaItem.h
        src/core/MediaTime.cpp
        src/core/MediaTime.h
        src/core/SequenceCursor.cpp
        src/core/SequenceCursor.h
        src/core/SignalTracker.cpp
        src/core/SignalTracker.h
        src/core/Logging.h
        src/core/Project.h
        src/engine/AudioInputDevice.h
        src/engine/AudioMixOutputs.cpp
        src/engine/AudioMixOutputs.h
        src/engine/AudioRing.cpp
        src/engine/AudioRing.h
        src/engine/AudioRingReader.cpp
        src/engine/AudioRingReader.h
        src/engine/BlackFade.cpp
        src/engine/BlackFade.h
        src/engine/Engine.h
        src/engine/ListenerPortProbe.cpp
        src/engine/ListenerPortProbe.h
        src/engine/MasterBusFeed.cpp
        src/engine/MasterBusFeed.h
        src/engine/ThumbnailSizes.cpp
        src/engine/ThumbnailSizes.h
        src/engine/ThumbnailRotation.cpp
        src/engine/ThumbnailRotation.h
        src/engine/NdiSourceInfo.h
        src/engine/PluginOutputs.cpp
        src/engine/PluginOutputs.h
        src/engine/RuntimeState.h
        src/media/AudioTimeline.cpp
        src/media/AudioTimeline.h
        src/media/ImageDecode.cpp
        src/media/ImageDecode.h
        src/media/StillFrame.cpp
        src/media/StillFrame.h
        src/media/SlideDeck.cpp
        src/media/SlideDeck.h
        src/media/SlideConversion.cpp
        src/media/SlideConversion.h
        src/media/SlideConversionRunner.cpp
        src/media/SlideConversionRunner.h
        src/media/SlideCache.cpp
        src/media/SlideCache.h
        src/media/SlidePageFolder.cpp
        src/media/SlidePageFolder.h
        src/media/TimedWavFile.cpp
        src/media/TimedWavFile.h
        src/media/WavWriter.cpp
        src/media/WavWriter.h
        src/engine/SimulatedAudioMixer.cpp
        src/engine/SimulatedAudioMixer.h
        src/engine/SimulatedDraftFrame.cpp
        src/engine/SimulatedDraftFrame.h
        src/engine/SimulatedEngine.cpp
        src/engine/SimulatedEngine.h
        src/engine/SimulatedInputMeters.cpp
        src/engine/SimulatedInputMeters.h
        src/engine/SimulatedSignals.cpp
        src/engine/SimulatedSignals.h
        src/engine/SimulatedPerformanceTest.cpp
        src/engine/SimulatedPerformanceTest.h
        src/ndi/NdiAbi.h
        src/ndi/NdiBufferSlots.cpp
        src/ndi/NdiBufferSlots.h
        src/ndi/NdiDiscovery.cpp
        src/ndi/NdiDiscovery.h
        src/ndi/NdiFinder.cpp
        src/ndi/NdiFinder.h
        src/ndi/NdiFrames.h
        src/ndi/NdiLibrary.cpp
        src/ndi/NdiLibrary.h
        src/ndi/NdiLibraryPaths.cpp
        src/ndi/NdiLibraryPaths.h
        src/ndi/NdiReceiver.cpp
        src/ndi/NdiReceiver.h
        src/ndi/NdiRuntime.cpp
        src/ndi/NdiRuntime.h
        src/ndi/NdiSendWorker.cpp
        src/ndi/NdiSendWorker.h
        src/ndi/NdiSender.cpp
        src/ndi/NdiSender.h
        src/models/ApiClientModel.cpp
        src/models/ApiClientModel.h
        src/models/ApiTokenModel.cpp
        src/models/ApiTokenModel.h
        src/models/AssistantMessagesModel.cpp
        src/models/AssistantMessagesModel.h
        src/models/AudioInputListModel.cpp
        src/models/AudioInputListModel.h
        src/models/AudioModel.cpp
        src/models/AudioModel.h
        src/models/InputAudioModel.cpp
        src/models/InputAudioModel.h
        src/models/InputStripFilterModel.cpp
        src/models/InputStripFilterModel.h
        src/models/ExternalOutputModel.cpp
        src/models/ExternalOutputModel.h
        src/models/GroupModel.cpp
        src/models/GroupModel.h
        src/models/InputFilterModel.cpp
        src/models/InputFilterModel.h
        src/models/InputModel.cpp
        src/models/InputModel.h
        src/models/MultiviewModel.cpp
        src/models/MultiviewModel.h
        src/models/NdiSourceModel.cpp
        src/models/NdiSourceModel.h
        src/models/PerformanceResultModel.cpp
        src/models/PerformanceResultModel.h
        src/models/PlaylistModel.cpp
        src/models/PlaylistModel.h
        src/models/RundownModel.cpp
        src/models/RundownModel.h
        src/models/SmartTabModel.cpp
        src/models/SmartTabModel.h
        src/models/UploadQueueModel.cpp
        src/models/UploadQueueModel.h
        src/models/WebhookDeliveryModel.cpp
        src/models/WebhookDeliveryModel.h
        src/models/WebhookModel.cpp
        src/models/WebhookModel.h
        src/licensing/AccountLogin.cpp
        src/licensing/AccountLogin.h
        src/licensing/FileLicenseStorage.cpp
        src/licensing/FileLicenseStorage.h
        src/licensing/HttpLicenseServer.cpp
        src/licensing/HttpLicenseServer.h
        src/licensing/LicenseClock.cpp
        src/licensing/LicenseClock.h
        src/licensing/LicenseController.cpp
        src/licensing/LicenseController.h
        src/licensing/LicenseDocument.cpp
        src/licensing/LicenseDocument.h
        src/licensing/LicenseGate.cpp
        src/licensing/LicenseGate.h
        src/licensing/LicenseKeys.cpp
        src/licensing/LicenseKeys.h
        src/licensing/LicenseServer.h
        src/licensing/LicenseStorage.h
        src/licensing/MachineIdentity.cpp
        src/licensing/MachineIdentity.h
        src/licensing/SignInLink.cpp
        src/licensing/SignInLink.h
        src/cloud/AccessTokenSource.h
        src/cloud/BandwidthLimiter.cpp
        src/cloud/BandwidthLimiter.h
        src/cloud/CloudClock.cpp
        src/cloud/CloudClock.h
        src/cloud/CloudDestination.h
        src/cloud/CloudMessage.cpp
        src/cloud/CloudMessage.h
        src/cloud/CloudSettings.cpp
        src/cloud/CloudSettings.h
        src/cloud/CloudSettingsController.cpp
        src/cloud/CloudSettingsController.h
        src/cloud/CloudUploadController.cpp
        src/cloud/CloudUploadController.h
        src/cloud/DriveAuth.cpp
        src/cloud/DriveAuth.h
        src/cloud/DriveClient.cpp
        src/cloud/DriveClient.h
        src/cloud/DriveConfig.cpp
        src/cloud/DriveConfig.h
        src/cloud/DriveDestination.cpp
        src/cloud/DriveDestination.h
        src/cloud/DriveFolders.cpp
        src/cloud/DriveFolders.h
        src/cloud/DriveUploadState.cpp
        src/cloud/DriveUploadState.h
        src/cloud/FileChunkReader.cpp
        src/cloud/FileChunkReader.h
        src/cloud/FileDigest.cpp
        src/cloud/FileDigest.h
        src/cloud/GoogleAccountController.cpp
        src/cloud/GoogleAccountController.h
        src/cloud/GoogleApp.cpp
        src/cloud/GoogleApp.h
        src/cloud/LocalCleanup.cpp
        src/cloud/LocalCleanup.h
        src/cloud/PacedBody.cpp
        src/cloud/PacedBody.h
        src/cloud/RequestLane.h
        src/cloud/S3Client.cpp
        src/cloud/S3Client.h
        src/cloud/S3Config.cpp
        src/cloud/S3Config.h
        src/cloud/S3Destination.cpp
        src/cloud/S3Destination.h
        src/cloud/S3UploadState.cpp
        src/cloud/S3UploadState.h
        src/cloud/S3Xml.cpp
        src/cloud/S3Xml.h
        src/cloud/SigV4Signer.cpp
        src/cloud/SigV4Signer.h
        src/cloud/UploadDispatcher.cpp
        src/cloud/UploadDispatcher.h
        src/cloud/UploadGate.cpp
        src/cloud/UploadGate.h
        src/cloud/UploadJob.cpp
        src/cloud/UploadJob.h
        src/cloud/UploadQueue.cpp
        src/cloud/UploadQueue.h
        src/cloud/UploadQueueStore.cpp
        src/cloud/UploadQueueStore.h
        src/cloud/UploadRunner.cpp
        src/cloud/UploadRunner.h
        src/update/QtUpdateNetwork.cpp
        src/update/QtUpdateNetwork.h
        src/update/QtUpdateTransfer.cpp
        src/update/QtUpdateTransfer.h
        src/update/ScriptUpdateInstaller.cpp
        src/update/ScriptUpdateInstaller.h
        src/update/SystemUpdateInstaller.cpp
        src/update/UpdateCheck.cpp
        src/update/UpdateCheck.h
        src/update/UpdateConfig.cpp
        src/update/UpdateConfig.h
        src/update/UpdateDownload.cpp
        src/update/UpdateDownload.h
        src/update/UpdateFeed.cpp
        src/update/UpdateFeed.h
        src/update/UpdateFeedSignature.cpp
        src/update/UpdateFeedSignature.h
        src/update/UpdateInstaller.h
        src/update/UpdateKeys.cpp
        src/update/UpdateNetwork.h
        src/update/UpdateRelease.h
        src/controllers/CurrentTabController.cpp
        src/controllers/CurrentTabController.h
        src/controllers/GroupsController.cpp
        src/controllers/FileDropController.cpp
        src/controllers/FileDropController.h
        src/controllers/InputSelection.cpp
        src/controllers/InputSelection.h
        src/controllers/MediaController.cpp
        src/controllers/MediaController.h
        src/controllers/BrowserController.cpp
        src/controllers/BrowserController.h
        src/controllers/BrowserInteractionController.cpp
        src/controllers/BrowserInteractionController.h
        src/controllers/DraftMediaTransport.cpp
        src/controllers/DraftMediaTransport.h
        src/controllers/PluginDraftFeed.cpp
        src/controllers/PluginDraftFeed.h
        src/controllers/DraftPreviewController.cpp
        src/controllers/DraftPreviewController.h
        src/controllers/EngineOutputSync.cpp
        src/controllers/EngineOutputSync.h
        src/controllers/ExternalOutputController.cpp
        src/controllers/ExternalOutputController.h
        src/controllers/MultiviewController.cpp
        src/controllers/MultiviewController.h
        src/controllers/MultiviewMeters.cpp
        src/controllers/MultiviewMeters.h
        src/controllers/NdiDiscoveryController.cpp
        src/controllers/NdiDiscoveryController.h
        src/controllers/InputAvailability.cpp
        src/controllers/InputAvailability.h
        src/controllers/NdiInputAvailability.cpp
        src/controllers/NdiInputAvailability.h
        src/controllers/OutputSourceChoices.cpp
        src/controllers/OutputSourceChoices.h
        src/controllers/OutputHealth.cpp
        src/controllers/OutputHealth.h
        src/controllers/ProgramLoudness.cpp
        src/controllers/ProgramLoudness.h
        src/controllers/RtmpProbe.cpp
        src/controllers/RtmpProbe.h
        src/controllers/RundownAirTimer.cpp
        src/controllers/RundownAirTimer.h
        src/controllers/RundownController.cpp
        src/controllers/RundownController.h
        src/controllers/RundownCueOffers.cpp
        src/controllers/RundownCueOffers.h
        src/controllers/RundownCues.h
        src/controllers/RundownDetails.cpp
        src/controllers/RundownDetails.h
        src/controllers/RundownOverlayCues.cpp
        src/controllers/RundownOverlayCues.h
        src/controllers/RundownPlayback.cpp
        src/controllers/RundownPlayback.h
        src/controllers/RundownProblem.cpp
        src/controllers/RundownProblem.h
        src/controllers/RundownSchedule.cpp
        src/controllers/RundownSchedule.h
        src/controllers/RundownSelection.cpp
        src/controllers/RundownSelection.h
        src/controllers/GroupsController.h
        src/controllers/CameraCatalog.cpp
        src/controllers/CameraCatalog.h
        src/controllers/InputsController.cpp
        src/controllers/InputsController.h
        src/controllers/InputMeterFeed.cpp
        src/controllers/InputMeterFeed.h
        src/controllers/InputSecrets.cpp
        src/controllers/InputSecrets.h
        src/controllers/InputSignalWatch.cpp
        src/controllers/InputSignalWatch.h
        src/controllers/OutputController.cpp
        src/controllers/OutputController.h
        src/controllers/OverlayController.cpp
        src/controllers/OverlayController.h
        src/controllers/AudioSettingsController.cpp
        src/controllers/AudioSettingsController.h
        src/controllers/AudioChannelChecks.cpp
        src/controllers/AudioChannelChecks.h
        src/controllers/AudioChannelsController.cpp
        src/controllers/AudioChannelsController.h
        src/controllers/AudioDeviceWatch.cpp
        src/controllers/AudioDeviceWatch.h
        src/controllers/AudioInputProbe.cpp
        src/controllers/AudioInputProbe.h
        src/controllers/AudioInputWatch.cpp
        src/controllers/AudioInputWatch.h
        src/controllers/ComputerOutputController.cpp
        src/controllers/ComputerOutputController.h
        src/controllers/InputAudioController.cpp
        src/controllers/InputAudioController.h
        src/controllers/InputAudioState.cpp
        src/controllers/InputAudioState.h
        src/controllers/AudioOutputGuard.cpp
        src/controllers/AudioOutputGuard.h
        src/controllers/AudioRouting.cpp
        src/controllers/AudioRouting.h
        src/controllers/EffectiveMix.h
        src/controllers/BusOutputUse.cpp
        src/controllers/BusOutputUse.h
        src/controllers/HeadphonesSolo.cpp
        src/controllers/HeadphonesSolo.h
        src/controllers/SampleRateController.cpp
        src/controllers/SampleRateController.h
        src/controllers/ComputerImpact.cpp
        src/controllers/ComputerImpact.h
        src/controllers/CloudUploadFeed.cpp
        src/controllers/CloudUploadFeed.h
        src/controllers/ColorPickerController.cpp
        src/controllers/ColorPickerController.h
        src/controllers/PerformanceStats.cpp
        src/controllers/PerformanceStats.h
        src/controllers/PerformanceTestController.cpp
        src/controllers/PerformanceTestController.h
        src/controllers/PerformanceTestStore.cpp
        src/controllers/PerformanceTestStore.h
        src/controllers/PlaylistClock.cpp
        src/controllers/PlaylistClock.h
        src/controllers/PlaylistController.cpp
        src/controllers/PlaylistController.h
        src/controllers/SwitcherController.cpp
        src/controllers/TransitionsController.cpp
        src/controllers/PresetLinkController.cpp
        src/controllers/PresetLinkController.h
        src/controllers/PresetsController.cpp
        src/controllers/PresetsController.h
        src/controllers/MultiCorderController.cpp
        src/controllers/MultiCorderController.h
        src/controllers/RecordingController.cpp
        src/controllers/RecordingController.h
        src/controllers/ReplayController.cpp
        src/controllers/ReplayController.h
        src/controllers/StreamConnectionTest.cpp
        src/controllers/StreamConnectionTest.h
        src/controllers/StreamingController.cpp
        src/controllers/StreamingController.h
        src/controllers/StingerPreload.cpp
        src/controllers/StingerPreload.h
        src/controllers/LocalNetworks.cpp
        src/controllers/LocalNetworks.h
        src/controllers/StreamUrls.cpp
        src/controllers/StreamUrls.h
        src/controllers/SwitcherController.h
        src/controllers/TransitionsController.h
        src/controllers/TriggerController.cpp
        src/controllers/WorkspaceController.cpp
        src/controllers/WorkspaceController.h
        src/controllers/MidiController.cpp
        src/controllers/MidiController.h
        src/controllers/MidiTexts.cpp
        src/controllers/MidiTexts.h
        src/controllers/ShortcutController.cpp
        src/controllers/ShortcutController.h
        src/controllers/ShortcutRunner.cpp
        src/controllers/ShortcutRunner.h
        src/controllers/ItemStep.cpp
        src/controllers/ItemStep.h
        src/controllers/TriggerController.h
        src/controllers/UpdateController.cpp
        src/controllers/UpdateController.h
        src/controllers/PluginActions.h
        src/controllers/PluginDrafts.h
        src/controllers/WebhookTriggers.h
        src/plugins/api/PluginTypes.h
        src/plugins/api/PluginHost.h
        src/plugins/api/FourclipPlugin.h
        src/plugins/host/PluginContext.cpp
        src/plugins/host/PluginContext.h
        src/plugins/host/PluginDraftRequests.cpp
        src/plugins/host/PluginDraftRequests.h
        src/plugins/host/PluginEventRules.cpp
        src/plugins/host/PluginEventRules.h
        src/plugins/host/PluginRegistry.cpp
        src/plugins/host/PluginRegistryInputTypes.cpp
        src/plugins/host/PluginRegistry.h
        src/plugins/host/PluginRundownCues.cpp
        src/plugins/host/PluginRundownCues.h
        src/plugins/ui/ExternalPluginModel.cpp
        src/plugins/ui/ExternalPluginModel.h
        src/plugins/ui/ExternalPluginSet.cpp
        src/plugins/ui/ExternalPluginSet.h
        src/plugins/ui/ExternalPluginsController.cpp
        src/plugins/ui/ExternalPluginsController.h
        src/plugins/ui/InstalledPluginSpec.cpp
        src/plugins/ui/InstalledPluginSpec.h
        src/plugins/ui/PackagePreview.cpp
        src/plugins/ui/PackagePreview.h
        src/plugins/ui/PluginInstallation.cpp
        src/plugins/ui/PluginInstallation.h
        src/plugins/ui/PluginPermissions.cpp
        src/plugins/ui/PluginPermissions.h
        src/plugins/ui/PluginStoreController.cpp
        src/plugins/ui/PluginStoreController.h
        src/plugins/ui/StoreDetailsView.cpp
        src/plugins/ui/StoreDetailsView.h
        src/plugins/ui/StoreListing.cpp
        src/plugins/ui/StoreListing.h
        src/plugins/ui/StorePackageCheck.cpp
        src/plugins/ui/StorePackageCheck.h
        src/plugins/ui/TrustedPluginKeys.cpp
        src/plugins/ui/TrustedPluginKeys.h
        src/controllers/AppMenuController.cpp
        src/controllers/AppMenuController.h
        src/controllers/AppPreferencesController.cpp
        src/controllers/AssistantController.cpp
        src/controllers/AssistantController.h
        src/controllers/AssistantSettingsController.cpp
        src/controllers/AssistantSettingsController.h
        src/controllers/AppPreferencesController.h
        src/controllers/ThemePreference.cpp
        src/controllers/ThemePreference.h
        src/controllers/MediaFolder.cpp
        src/controllers/MediaFolder.h
        src/controllers/MediaPackController.cpp
        src/controllers/MediaPackController.h
        src/controllers/MissingMediaController.cpp
        src/controllers/MissingMediaController.h
        src/controllers/SlideConversionController.cpp
        src/controllers/SlideConversionController.h
        src/controllers/OnAirSourceUpdates.cpp
        src/controllers/OnAirSourceUpdates.h
        src/controllers/OnAirWatch.cpp
        src/controllers/OnAirWatch.h
        src/controllers/OnboardingController.cpp
        src/controllers/OnboardingController.h
        src/controllers/TourCameras.cpp
        src/controllers/TourCameras.h
        src/controllers/TourController.cpp
        src/controllers/TourController.h
        src/controllers/TourDialogGuide.cpp
        src/controllers/TourDialogGuide.h
        src/controllers/TourProgress.cpp
        src/controllers/TourProgress.h
        src/controllers/TourRehearsal.cpp
        src/controllers/TourRehearsal.h
        src/controllers/TourSteps.cpp
        src/controllers/TourSteps.h
        src/controllers/TrainingMode.cpp
        src/controllers/TrainingMode.h
        src/controllers/TrainingSession.cpp
        src/controllers/TrainingSession.h
        src/controllers/VideoSettingsController.cpp
        src/controllers/VideoSettingsController.h
        src/display/DisplayHost.cpp
        src/display/DisplayHost.h
        src/display/FrameView.cpp
        src/display/FrameView.h
        src/display/PageInputArea.cpp
        src/display/PageInputArea.h
        src/display/QrCodeView.cpp
        src/display/QrCodeView.h
        src/display/QtScreenList.cpp
        src/display/QtScreenList.h
        src/display/ScreenList.h
        src/display/ThumbnailHost.cpp
        src/display/ThumbnailHost.h
        src/display/ThumbnailTexture.cpp
        src/display/ThumbnailTexture.h
        src/display/ThumbnailView.cpp
        src/display/ThumbnailView.h
        src/display/VideoTarget.cpp
        src/display/VideoTarget.h
        src/display/VideoSurface.cpp
        src/display/VideoSurface.h
        src/app/AppController.cpp
        src/app/AppControllerPlugins.cpp
        src/app/AppControllerApi.cpp
        src/app/AppControllerAssistant.cpp
        src/app/AppControllerLicense.cpp
        src/app/AppControllerAudio.cpp
        src/app/AppControllerComputer.cpp
        src/app/AppControllerOnboarding.cpp
        src/app/AppController.h
        src/app/AppPaths.cpp
        src/app/AppPaths.h
        src/app/LogFile.cpp
        src/app/LogFile.h
        src/app/LogFolder.cpp
        src/app/LogFolder.h
        src/app/UiStallWatch.cpp
        src/app/UiStallWatch.h
        src/app/LegacyAiroData.cpp
        src/app/LegacyAiroData.h
        src/app/NdiMachineName.cpp
        src/app/NdiMachineName.h
        src/app/IncomingLinks.cpp
        src/app/IncomingLinks.h
        src/app/LinkRelay.cpp
        src/app/LinkRelay.h
        src/app/OpenUrlEventFilter.cpp
        src/app/OpenUrlEventFilter.h
        src/app/ShortcutKeyFilter.cpp
        src/app/ShortcutKeyFilter.h
        src/app/ThirdPartyNotices.cpp
        src/app/ThirdPartyNotices.h
                src/app/AppMenuTranslator.cpp
        src/app/AppMenuTranslator.h
        src/app/LanguageController.cpp
        src/app/LanguageController.h
        src/app/PluginEventBridge.cpp
        src/app/PluginEventBridge.h
        src/assistant/ActionCatalog.cpp
        src/assistant/ActionCatalog.h
        src/assistant/ActionSummary.cpp
        src/assistant/ActionSummary.h
        src/assistant/AiClient.h
        src/assistant/AssistantAction.h
        src/assistant/AssistantCalls.cpp
        src/assistant/AssistantCalls.h
        src/assistant/AssistantKey.cpp
        src/assistant/AssistantKey.h
        src/assistant/AssistantPrompt.cpp
        src/assistant/AssistantPrompt.h
        src/assistant/ClaudeAiClient.cpp
        src/assistant/ClaudeAiClient.h
        src/assistant/ClaudeMessages.cpp
        src/assistant/ClaudeMessages.h
        src/api/ApiAudioFunctions.cpp
        src/api/ApiAudioFunctions.h
        src/api/ApiAudioState.cpp
        src/api/ApiAudioState.h
        src/api/ApiAnnouncement.cpp
        src/api/ApiAnnouncement.h
        src/api/ApiChannel.cpp
        src/api/ApiChannel.h
        src/api/ApiClientInfo.h
        src/api/ApiClientToken.cpp
        src/api/ApiClientToken.h
        src/api/ApiEndpoint.h
        src/api/ApiController.cpp
        src/api/ApiController.h
        src/api/ApiFunctions.cpp
        src/api/ApiFunctions.h
        src/api/ApiInputs.cpp
        src/api/ApiInputs.h
        src/api/ApiPairing.cpp
        src/api/ApiPairing.h
        src/api/ApiPairingLink.cpp
        src/api/ApiPairingLink.h
        src/api/ApiPermissions.cpp
        src/api/ApiPermissions.h
        src/api/ApiPluginFunctions.cpp
        src/api/ApiPluginFunctions.h
        src/api/ApiProtocol.cpp
        src/api/ApiProtocol.h
        src/api/ApiQueuePositions.cpp
        src/api/ApiQueuePositions.h
        src/api/ApiServer.cpp
        src/api/ApiServer.h
        src/api/ApiSnapshots.cpp
        src/api/ApiSnapshots.h
        src/api/ApiSettings.cpp
        src/api/ApiSettings.h
        src/api/ApiSocketTools.cpp
        src/api/ApiSocketTools.h
        src/api/ApiState.cpp
        src/api/ApiState.h
        src/api/ApiTargets.h
        src/api/ApiToken.cpp
        src/api/ApiToken.h
        src/api/ApiTokenRegistry.cpp
        src/api/ApiTokenRegistry.h
        src/api/ApiTokenStorage.cpp
        src/api/ApiTokenStorage.h
        src/api/ApiTransitionFunctions.cpp
        src/api/ApiTransitionFunctions.h
        src/api/ApiTransitionState.cpp
        src/api/ApiTransitionState.h
        src/api/HttpApiServer.cpp
        src/api/HttpApiServer.h
        src/api/WebSocketApiServer.cpp
        src/api/WebSocketApiServer.h
        src/api/obsws/ObsWebSocketServer.cpp
        src/api/obsws/ObsWebSocketServer.h
        src/api/obsws/ObsWsAudioRequests.cpp
        src/api/obsws/ObsWsAudioRequests.h
        src/api/obsws/ObsWsAuth.cpp
        src/api/obsws/ObsWsAuth.h
        src/api/obsws/ObsWsBatch.cpp
        src/api/obsws/ObsWsBatch.h
        src/api/obsws/ObsWsCodes.h
        src/api/obsws/ObsWsEvents.cpp
        src/api/obsws/ObsWsEvents.h
        src/api/obsws/ObsWsGeneralRequests.cpp
        src/api/obsws/ObsWsGeneralRequests.h
        src/api/obsws/ObsWsMessages.cpp
        src/api/obsws/ObsWsMessages.h
        src/api/obsws/ObsWsNames.cpp
        src/api/obsws/ObsWsNames.h
        src/api/obsws/ObsWsOutputRequests.cpp
        src/api/obsws/ObsWsOutputRequests.h
        src/api/obsws/ObsWsRequestData.cpp
        src/api/obsws/ObsWsRequestData.h
        src/api/obsws/ObsWsRequests.cpp
        src/api/obsws/ObsWsRequests.h
        src/api/obsws/ObsWsResult.h
        src/api/obsws/ObsWsSceneRequests.cpp
        src/api/obsws/ObsWsSceneRequests.h
        src/api/obsws/ObsWsTransitionRequests.cpp
        src/api/obsws/ObsWsTransitionRequests.h
        src/webhooks/CloudWebhookEvents.cpp
        src/webhooks/CloudWebhookEvents.h
        src/webhooks/DeliveryHistory.cpp
        src/webhooks/DeliveryHistory.h
        src/webhooks/InputSignalWebhookEvents.cpp
        src/webhooks/InputSignalWebhookEvents.h
        src/webhooks/OutputWebhookEvents.cpp
        src/webhooks/OutputWebhookEvents.h
        src/webhooks/PerformanceAlarm.cpp
        src/webhooks/PerformanceAlarm.h
        src/webhooks/SwitcherWebhookEvents.cpp
        src/webhooks/SwitcherWebhookEvents.h
        src/webhooks/SystemWebhookEvents.cpp
        src/webhooks/SystemWebhookEvents.h
        src/webhooks/Webhook.cpp
        src/webhooks/Webhook.h
        src/webhooks/WebhookCatalog.cpp
        src/webhooks/WebhookCatalog.h
        src/webhooks/WebhookController.cpp
        src/webhooks/WebhookController.h
        src/webhooks/WebhookDelivery.cpp
        src/webhooks/WebhookDelivery.h
        src/webhooks/WebhookDeliveryLog.cpp
        src/webhooks/WebhookDeliveryLog.h
        src/webhooks/WebhookDispatcher.cpp
        src/webhooks/WebhookDispatcher.h
        src/webhooks/WebhookEnvelope.cpp
        src/webhooks/WebhookEnvelope.h
        src/webhooks/WebhookEventSource.cpp
        src/webhooks/WebhookEventSource.h
        src/webhooks/WebhookEvents.cpp
        src/webhooks/WebhookEvents.h
        src/webhooks/WebhookPayloads.cpp
        src/webhooks/WebhookPayloads.h
        src/webhooks/WebhookRequests.cpp
        src/webhooks/WebhookRequests.h
        src/webhooks/WebhookScheduler.cpp
        src/webhooks/WebhookScheduler.h
        src/webhooks/WebhookSecrets.cpp
        src/webhooks/WebhookSecrets.h
        src/webhooks/WebhookSender.cpp
        src/webhooks/WebhookSender.h
        src/webhooks/WebhookStore.cpp
        src/webhooks/WebhookStore.h
        src/webhooks/WebhookTester.cpp
        src/webhooks/WebhookTester.h
        src/webhooks/WebhookTexts.cpp
        src/webhooks/WebhookTexts.h
        src/webhooks/WebhookTimes.cpp
        src/webhooks/WebhookTimes.h
)

# O registrador de tipos QML inclui os cabeçalhos pelo nome do arquivo,
# então cada pasta precisa estar no include path (PUBLIC: os testes também usam).
target_include_directories(fourclipui PUBLIC
    src/core
    src/core/templates
    src/engine
    src/media
    src/models
    src/ndi
    src/controllers
    src/presets
    src/platform
    src/display
    src/app
    src/api
    src/api/obsws
    src/assistant
    src/webhooks
    src/cloud
    src/licensing
    src/update
    src/plugins/api
    src/plugins/host
    src/plugins/ui
)

target_link_libraries(fourclipui PUBLIC
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Pdf
    Qt6::Network
    Qt6::Concurrent
    Qt6::NetworkAuth
    Qt6::WebSockets
    Qt6::HttpServer
    Qt6::Multimedia
    # Plugins instaláveis (pacotes, processo separado, loja): bibliotecas próprias, sem QML.
    fourclip_plugin_packages
    fourclip_plugin_external
    fourclip_plugin_store
)
target_link_libraries(fourclipui PRIVATE Qt6::GuiPrivate) # QRhi da ThumbnailTexture

# Tratador de links do macOS no fim do processo (UrlEventHandlerGuard): Objective-C++.
if(APPLE)
    enable_language(OBJCXX)
    set(CMAKE_OBJCXX_STANDARD 20)
    set(CMAKE_OBJCXX_STANDARD_REQUIRED ON)
    target_sources(fourclipui PRIVATE src/platform/UrlEventHandlerGuardMac.mm src/platform/UrlEventHandlerGuard.h)
    target_link_libraries(fourclipui PUBLIC "-framework CoreServices" "-framework Foundation")
else()
    target_sources(fourclipui PRIVATE src/platform/UrlEventHandlerGuardNone.cpp src/platform/UrlEventHandlerGuard.h)
endif()

# Minidump das quedas (CrashDump). Windows: dbghelp (MiniDumpWriteDump), ainda não compilado aqui.
if(WIN32)
    target_sources(fourclipui PRIVATE src/platform/CrashDumpWindows.cpp src/platform/CrashDump.h)
    target_link_libraries(fourclipui PUBLIC dbghelp)
else()
    target_sources(fourclipui PRIVATE src/platform/CrashDumpNone.cpp src/platform/CrashDump.h)
endif()

# Sem economia de energia no vídeo (ProcessPriority). Windows: SetProcessInformation, ainda não
# compilado aqui.
if(WIN32)
    target_sources(fourclipui PRIVATE src/platform/ProcessPriorityWindows.cpp src/platform/ProcessPriority.h)
else()
    target_sources(fourclipui PRIVATE src/platform/ProcessPriorityNone.cpp src/platform/ProcessPriority.h)
endif()

if(APPLE)
    target_sources(fourclipui PRIVATE src/platform/KeychainSecretStore.cpp src/platform/KeychainSecretStore.h
                                  src/platform/MacMidiInput.cpp src/platform/MacMidiInput.h
                                  src/platform/MacSleepInhibitor.cpp src/platform/MacSleepInhibitor.h
                                  src/platform/MacServiceAnnouncer.cpp src/platform/MacServiceAnnouncer.h)
    # SystemConfiguration: nome amigável do computador (ComputerName). O dns_sd.h do Bonjour
    # vem na libSystem.
    target_link_libraries(fourclipui PUBLIC "-framework Security" "-framework CoreFoundation" "-framework IOKit"
                                        "-framework CoreMIDI" "-framework SystemConfiguration")
endif()

# Anúncio mDNS fora do macOS (ServiceAnnouncer). Ainda não compilados nem testados: o
# desenvolvimento é no macOS. Windows 10+: mDNS do próprio sistema (windns.h, dnsapi).
if(WIN32)
    target_sources(fourclipui PRIVATE src/platform/WindowsServiceAnnouncer.cpp src/platform/WindowsServiceAnnouncer.h)
    target_link_libraries(fourclipui PUBLIC dnsapi)
endif()

# Cofre de segredos fora do macOS (SecretStore). Também ainda não compilados nem testados.
# Windows: Gerenciador de Credenciais (wincred.h, advapi32).
if(WIN32)
    target_sources(fourclipui PRIVATE src/platform/WindowsSecretStore.cpp src/platform/WindowsSecretStore.h)
    target_link_libraries(fourclipui PUBLIC advapi32)
endif()
# Linux: Secret Service pela libsecret-1 (pkg-config). Sem ela, os segredos ficam em memória e
# somem ao fechar o 4clip (o log avisa ao abrir).
if(UNIX AND NOT APPLE)
    option(FOURCLIP_WITH_LIBSECRET "Guardar chaves e tokens no Secret Service (precisa de libsecret-1)" ON)
    if(FOURCLIP_WITH_LIBSECRET)
        find_package(PkgConfig QUIET)
        if(PkgConfig_FOUND)
            pkg_check_modules(LIBSECRET QUIET IMPORTED_TARGET libsecret-1)
        endif()
    endif()
    if(FOURCLIP_WITH_LIBSECRET AND LIBSECRET_FOUND)
        target_sources(fourclipui PRIVATE src/platform/LibsecretSecretStore.cpp src/platform/LibsecretSecretStore.h)
        target_link_libraries(fourclipui PUBLIC PkgConfig::LIBSECRET)
        target_compile_definitions(fourclipui PRIVATE FOURCLIP_HAS_LIBSECRET)
    else()
        message(STATUS "Sem libsecret-1: no Linux, chaves e tokens ficam só em memória e somem ao fechar")
    endif()
endif()
# Linux: Avahi (avahi-client pelo pkg-config); sem ele, o 4clip não se anuncia (o app acha pelo QR).
if(UNIX AND NOT APPLE)
    option(FOURCLIP_WITH_AVAHI "Anunciar o 4clip na rede local pelo Avahi (precisa de avahi-client)" ON)
    if(FOURCLIP_WITH_AVAHI)
        find_package(PkgConfig QUIET)
        if(PkgConfig_FOUND)
            # avahi-common traz avahi_threaded_poll_*, avahi_strerror e avahi_string_list_*: o
            # avahi-client.pc só lista -lavahi-client, e o linker do Debian não puxa a outra.
            pkg_check_modules(AVAHI_CLIENT QUIET IMPORTED_TARGET avahi-client avahi-common)
        endif()
    endif()
    if(FOURCLIP_WITH_AVAHI AND AVAHI_CLIENT_FOUND)
        target_sources(fourclipui PRIVATE src/platform/AvahiServiceAnnouncer.cpp src/platform/AvahiServiceAnnouncer.h)
        target_link_libraries(fourclipui PUBLIC PkgConfig::AVAHI_CLIENT)
        target_compile_definitions(fourclipui PRIVATE FOURCLIP_HAS_AVAHI)
    else()
        message(STATUS "Sem avahi-client: o 4clip não se anuncia por mDNS no Linux (o app acha pelo QR)")
    endif()
endif()

fourclip_set_compiler_options(fourclipui)

# Conferência opcional do src/ndi/NdiAbi.h (declarações próprias do C API do NDI) contra os
# headers do SDK, só em tempo de compilação. Sem o SDK (o normal) nada muda: o runtime do NDI é
# sempre carregado em execução. No macOS: -DFOURCLIP_NDI_SDK_DIR="/Library/NDI SDK for Apple".
set(FOURCLIP_NDI_SDK_DIR "" CACHE PATH "Pasta do SDK do NDI (só para conferir o NdiAbi.h; opcional)")
if(FOURCLIP_NDI_SDK_DIR AND EXISTS "${FOURCLIP_NDI_SDK_DIR}/include/Processing.NDI.Lib.h")
    add_library(fourclip_ndi_abi_check OBJECT src/ndi/NdiAbiCheck.cpp)
    target_include_directories(fourclip_ndi_abi_check PRIVATE src/ndi "${FOURCLIP_NDI_SDK_DIR}/include")
    fourclip_set_compiler_options(fourclip_ndi_abi_check)
    add_dependencies(fourclipui fourclip_ndi_abi_check) # falha o build se o layout divergir
endif()

# Só o GoogleApp.cpp recebe a identidade do Google (mudar o client ID não recompila o resto).
set(fourclip_google_definitions "")
if(FOURCLIP_GOOGLE_CLIENT_ID)
    list(APPEND fourclip_google_definitions "FOURCLIP_GOOGLE_CLIENT_ID=\"${FOURCLIP_GOOGLE_CLIENT_ID}\"")
endif()
if(FOURCLIP_GOOGLE_CLIENT_SECRET)
    list(APPEND fourclip_google_definitions "FOURCLIP_GOOGLE_CLIENT_SECRET=\"${FOURCLIP_GOOGLE_CLIENT_SECRET}\"")
endif()
set_source_files_properties(src/cloud/GoogleApp.cpp PROPERTIES COMPILE_DEFINITIONS "${fourclip_google_definitions}")

# Só esses dois arquivos recebem a chave e o endereço do servidor de licenças.
if(FOURCLIP_LICENSE_PUBLIC_KEYS)
    set_source_files_properties(src/licensing/LicenseKeys.cpp PROPERTIES
        COMPILE_DEFINITIONS "FOURCLIP_LICENSE_PUBLIC_KEYS=\"${FOURCLIP_LICENSE_PUBLIC_KEYS}\"")
endif()
if(FOURCLIP_LICENSE_SERVER_URL)
    set_source_files_properties(src/licensing/HttpLicenseServer.cpp PROPERTIES
        COMPILE_DEFINITIONS "FOURCLIP_LICENSE_SERVER_URL=\"${FOURCLIP_LICENSE_SERVER_URL}\"")
endif()

# ---------------------------------------------------------------------------
# Plugins. fourclip_plugin_api: só os cabeçalhos do contrato (src/plugins/api) e o InputId.
# Os plugins que vêm com o 4clip ficam em plugins/ e linkam só nele.
# ---------------------------------------------------------------------------
add_library(fourclip_plugin_api INTERFACE)
target_include_directories(fourclip_plugin_api INTERFACE src/plugins/api src/core)
target_link_libraries(fourclip_plugin_api INTERFACE Qt6::Core)
find_package(Qt6 6.8 REQUIRED COMPONENTS Network)
if(FOURCLIP_BUILD_TESTS)
    enable_testing() # antes dos plugins: os testes deles também entram no ctest
endif()
add_subdirectory(plugins/common) # biblioteca comum dos plugins (desenho, rede, servidor local)
add_subdirectory(plugins/meuhinario)
add_subdirectory(plugins/biblia)
# Placar: fora do 4clip desde a 0.2.2 (vai para a loja como plugin instalável). Continua compilando
# com os testes dele, mas não entra no app.
add_subdirectory(plugins/placar)

# Plugins instaláveis (docs/plugins/SISTEMA-DE-PLUGINS.md, "Plugins instaláveis"): pacote
# .4clipplugin assinado (ed25519 pela OpenSSL), processo separado por Qt Remote Objects, SDK e loja.
# Módulo também listado em FOURCLIP_QT_NOTICE_MODULES (avisos de terceiros).
find_package(Qt6 6.8 REQUIRED COMPONENTS RemoteObjects)
if(APPLE AND NOT OPENSSL_ROOT_DIR AND EXISTS /opt/homebrew/opt/openssl@3)
    set(OPENSSL_ROOT_DIR /opt/homebrew/opt/openssl@3)
endif()
find_package(OpenSSL 3 REQUIRED COMPONENTS Crypto)
find_package(ZLIB REQUIRED)
add_subdirectory(src/plugins/packages)
add_subdirectory(src/plugins/remote)
add_subdirectory(src/plugins/external)
add_subdirectory(src/plugins/sdk)
add_subdirectory(src/plugins/store)
add_subdirectory(plugins/exemplo-externo)

# ---------------------------------------------------------------------------
# fourclipobs: motor real sobre a libobs (opcional). Os testes não dependem dele.
# ---------------------------------------------------------------------------
if(FOURCLIP_WITH_LIBOBS)
    if(APPLE)
        enable_language(OBJCXX)
        set(CMAKE_OBJCXX_STANDARD 20)
        set(CMAKE_OBJCXX_STANDARD_REQUIRED ON)
    endif()
    include(cmake/Libobs.cmake)
    fourclip_find_libobs()

    # O que muda por sistema (src/obs/ObsPlatform.h, PlatformDevices.h): uma implementação cada.
    if(WIN32)
        set(FOURCLIP_OBS_PLATFORM_SOURCES src/obs/ObsPlatformWindows.cpp src/obs/WindowsDevices.cpp
                                      src/obs/ObsGpuQueriesNone.cpp)
        set(FOURCLIP_OBS_PLATFORM_EXTRA src/obs/CefAppSupportNone.cpp)
    elseif(APPLE)
        set(FOURCLIP_OBS_PLATFORM_SOURCES src/obs/ObsPlatformMac.cpp src/obs/MacDevices.cpp
                                      src/obs/ObsGpuQueriesGl.cpp)
        set(FOURCLIP_OBS_PLATFORM_EXTRA src/obs/CefAppSupport.mm)
    else()
        set(FOURCLIP_OBS_PLATFORM_SOURCES src/obs/ObsPlatformLinux.cpp src/obs/LinuxDevices.cpp
                                      src/obs/ObsGpuQueriesGl.cpp)
        set(FOURCLIP_OBS_PLATFORM_EXTRA src/obs/CefAppSupportNone.cpp)
    endif()

    set(FOURCLIP_OBS_SOURCES
        ${FOURCLIP_OBS_PLATFORM_SOURCES}
        src/obs/ObsAlwaysOnAudio.cpp
        src/obs/ObsAudioFilters.cpp
        src/obs/ObsAudioIsoFile.cpp
        src/obs/ObsAudioIsoSet.cpp
        src/obs/ObsAudioMixer.cpp
        src/obs/ObsAudioTap.cpp
        src/obs/ObsBenchMeter.cpp
        src/obs/ObsBenchScene.cpp
        src/obs/ObsBlackFade.cpp
        src/obs/ObsBrowserSource.cpp
        src/obs/ObsCameraScan.cpp
        src/obs/ObsDeviceGate.cpp
        src/obs/ObsDeviceProbe.cpp
        src/obs/ObsDisplays.cpp
        src/obs/ObsDraftPreview.cpp
        src/obs/ObsEncoderScaling.cpp
        src/obs/ObsEncoders.cpp
        src/obs/ObsEngine.cpp
        src/obs/ObsEngineMedia.cpp
        src/obs/ObsEngineAudio.cpp
        src/obs/ObsEngineBrowser.cpp
        src/obs/ObsEngineInputFrame.cpp
        src/obs/ObsEngineNdi.cpp
        src/obs/ObsEngineSignals.cpp
        src/obs/ObsEngineTransitions.cpp
        src/obs/ObsEnginePerformance.cpp
        src/obs/ObsFrameDropLog.cpp
        src/obs/ObsFrameSource.cpp
        src/obs/ObsFrameFit.cpp
        src/obs/ObsGpuProfiler.cpp
        src/obs/ObsImageFilters.cpp
        src/obs/ObsInputAudioTap.cpp
        src/obs/ObsInputFrame.cpp
        src/obs/ObsInputMeters.cpp
        src/obs/ObsInputScenes.cpp
        src/obs/ObsIsoRecorder.cpp
        src/obs/ObsLayerFit.cpp
        src/obs/ObsLayerStack.cpp
        src/obs/ObsLayout.cpp
        src/obs/ObsScaleFilter.cpp
        src/obs/ObsSignalProbe.cpp
        src/obs/ObsMediaMonitor.cpp
        src/obs/ObsMediaOnAir.cpp
        src/obs/ObsMediaResume.cpp
        src/obs/ObsMergeTransition.cpp
        src/obs/ObsNdiAudioFeed.cpp
        src/obs/ObsNdiCapture.cpp
        src/obs/ObsNdiOutput.cpp
        src/obs/ObsNdiOutputs.cpp
        src/obs/ObsNdiSource.cpp
        src/obs/ObsNdiVideoFeed.cpp
        src/obs/ObsPageInput.cpp
        src/obs/ObsPerformanceTest.cpp
        src/obs/ObsLoudness.cpp
        src/obs/ObsMasterBus.cpp
        src/obs/ObsPlacement.cpp
        src/obs/ObsProgramBus.cpp
        src/obs/ObsProgramEncoders.cpp
        src/obs/ObsRawVideoOutput.cpp
        src/obs/ObsRecorder.cpp
        src/obs/ObsReplayBuffer.cpp
        src/obs/ObsVideoColor.cpp
        src/obs/ObsVideoReset.cpp
        src/obs/ObsRuntime.cpp
        src/obs/ObsSequencePlayer.cpp
        src/obs/ObsShownInputs.cpp
        src/obs/ObsSourcesRebuild.cpp
        src/obs/ObsSourceFactory.cpp
        src/obs/ObsStinger.cpp
        src/obs/ObsStingerCache.cpp
        src/obs/ObsVideoDurations.cpp
        src/obs/ObsStreamer.cpp
        src/obs/ObsStreamSignals.cpp
        src/obs/ObsCameraTypes.cpp
        src/obs/ObsSourceRelease.cpp
        src/obs/ObsStreamSource.cpp
        src/obs/ObsThumbnails.cpp
        src/obs/ObsTransitionSet.cpp
        src/obs/ObsWindowSystem.cpp
    )
    add_library(fourclipobs STATIC
        ${FOURCLIP_OBS_SOURCES}
        ${FOURCLIP_OBS_PLATFORM_EXTRA}
        src/obs/CefAppSupport.h
        src/obs/PlatformDevices.h
        src/obs/ObsPlatform.h
        src/obs/ObsPlatformNames.h
        src/obs/ObsAlwaysOnAudio.h
        src/obs/ObsAudioFilters.h
        src/obs/ObsAudioIsoFile.h
        src/obs/ObsAudioIsoSet.h
        src/obs/ObsAudioMixer.h
        src/obs/ObsAudioTap.h
        src/obs/ObsBenchMeter.h
        src/obs/ObsBenchScene.h
        src/obs/ObsBrowserSource.h
        src/obs/ObsCameraScan.h
        src/obs/ObsDeviceGate.h
        src/obs/ObsDeviceProbe.h
        src/obs/ObsDisplays.h
        src/obs/ObsDraftPreview.h
        src/obs/ObsEncoderScaling.h
        src/obs/ObsEncoders.h
        src/obs/ObsEngine.h
        src/obs/ObsEngineParts.h
        src/obs/ObsBlackFade.h
        src/obs/ObsFrameDropLog.h
        src/obs/ObsFrameSource.h
        src/obs/ObsFrameFit.h
        src/obs/ObsGpuProfiler.h
        src/obs/ObsGpuQueries.h
        src/obs/ObsImageFilters.h
        src/obs/ObsInputAudioTap.h
        src/obs/ObsInputMeters.h
        src/obs/ObsInputScenes.h
        src/obs/ObsIsoRecorder.h
        src/obs/ObsLayerFit.h
        src/obs/ObsLayerStack.h
        src/obs/ObsLayout.h
        src/obs/ObsScaleFilter.h
        src/obs/ObsSignalProbe.h
        src/obs/ObsMediaMonitor.h
        src/obs/ObsMediaOnAir.h
        src/obs/ObsMediaResume.h
        src/obs/ObsMergeTransition.h
        src/obs/ObsNdiAudioFeed.h
        src/obs/ObsNdiCapture.h
        src/obs/ObsNdiOutput.h
        src/obs/ObsNdiOutputs.h
        src/obs/ObsNdiSource.h
        src/obs/ObsNdiVideoFeed.h
        src/obs/ObsPageInput.h
        src/obs/ObsPerformanceTest.h
        src/obs/ObsLoudness.h
        src/obs/ObsMasterBus.h
        src/obs/ObsPlacement.h
        src/obs/ObsProgramBus.h
        src/obs/ObsProgramEncoders.h
        src/obs/ObsRawVideoOutput.h
        src/obs/ObsRecorder.h
        src/obs/ObsReplayBuffer.h
        src/obs/ObsVideoColor.h
        src/obs/ObsVideoReset.h
        src/obs/ObsRuntime.h
        src/obs/ObsSequencePlayer.h
        src/obs/ObsShownInputs.h
        src/obs/ObsSourcesRebuild.h
        src/obs/ObsSourceFactory.h
        src/obs/ObsStinger.h
        src/obs/ObsStingerCache.h
        src/obs/ObsVideoDurations.h
        src/obs/ObsStreamer.h
        src/obs/ObsStreamSignals.h
        src/obs/ObsCameraTypes.h
        src/obs/ObsSourceRelease.h
        src/obs/ObsStreamSource.h
        src/obs/ObsThumbnails.h
        src/obs/ObsTransitionSet.h
        src/obs/ObsWindowSystem.h
    )
    # No macOS os cabeçalhos da libobs usam o tipo `id` do Objective-C.
    if(APPLE)
        set_source_files_properties(${FOURCLIP_OBS_SOURCES} PROPERTIES LANGUAGE OBJCXX)
    endif()
    target_include_directories(fourclipobs PUBLIC src/obs)
    target_link_libraries(fourclipobs PUBLIC fourclipui OBS::libobs)
    if(APPLE)
        target_link_libraries(fourclipobs PRIVATE "-framework AVFoundation" "-framework AppKit" "-framework CoreGraphics" "-framework Foundation")
    elseif(UNIX)
        # Consultas de tempo da placa (ObsGpuQueriesGl.cpp) no contexto OpenGL da libobs.
        find_package(OpenGL REQUIRED COMPONENTS OpenGL)
        target_link_libraries(fourclipobs PRIVATE OpenGL::OpenGL)
    elseif(WIN32)
        # COM da thread que lê as câmeras em segundo plano (WindowsDevices.cpp, CoInitializeEx).
        target_link_libraries(fourclipobs PRIVATE ole32)
    endif()
    set(fourclip_obs_loaded_plugins ${FOURCLIP_OBS_PLUGINS})
    if(FOURCLIP_WITH_BROWSER)
        list(APPEND fourclip_obs_loaded_plugins ${FOURCLIP_OBS_BROWSER_PLUGIN})
    endif()
    list(JOIN fourclip_obs_loaded_plugins "," fourclip_obs_plugin_list)
    target_compile_definitions(fourclipobs PRIVATE FOURCLIP_OBS_PLUGINS="${fourclip_obs_plugin_list}")
    fourclip_set_compiler_options(fourclipobs)
endif()

# ---------------------------------------------------------------------------
# Aplicativo
# ---------------------------------------------------------------------------
qt_add_executable(fourclip src/main.cpp)

target_link_libraries(fourclip PRIVATE fourclipui fourclipuiplugin meuhinario_plugin meuhinario_pluginplugin
    biblia_plugin biblia_pluginplugin)
if(FOURCLIP_WITH_LIBOBS)
    target_link_libraries(fourclip PRIVATE fourclipobs)
    target_compile_definitions(fourclip PRIVATE FOURCLIP_WITH_LIBOBS)
    fourclip_bundle_libobs(fourclip)
endif()
target_compile_definitions(fourclip PRIVATE FOURCLIP_VERSION="${PROJECT_VERSION}")
# Build mostrado no "Sobre o 4clip": commit curto lido ao configurar (vazio fora do git). Só o
# AppMenuController recebe a definição, para um commit novo não recompilar a biblioteca toda.
if(NOT DEFINED FOURCLIP_BUILD_ID)
    execute_process(COMMAND git rev-parse --short=7 HEAD
        WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        OUTPUT_VARIABLE FOURCLIP_BUILD_ID OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
endif()
set_property(SOURCE src/controllers/AppMenuController.cpp TARGET_DIRECTORY fourclipui
    APPEND PROPERTY COMPILE_DEFINITIONS FOURCLIP_BUILD_ID="${FOURCLIP_BUILD_ID}")
fourclip_set_compiler_options(fourclip)

set_target_properties(fourclip PROPERTIES
    OUTPUT_NAME 4clip
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_GUI_IDENTIFIER io.fourclip.studio
    MACOSX_BUNDLE_INFO_PLIST "${PROJECT_SOURCE_DIR}/cmake/Info.plist.in"
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
    WIN32_EXECUTABLE TRUE
)
# Linux: executável em minúsculas, como manda a convenção do sistema (/usr/bin/fourclip).
if(UNIX AND NOT APPLE)
    set_target_properties(fourclip PROPERTIES OUTPUT_NAME fourclip)
endif()
if(FOURCLIP_WITH_LIBOBS)
    # Depois das propriedades: o script usa o identificador do pacote nos auxiliares do CEF.
    fourclip_bundle_obs_browser(fourclip)
endif()

# Ícones do app, gerados por tools/make-icon.sh a partir dos SVGs de design/logo.
# macOS: .icns no bundle (Dock, Finder). Windows: .ico no executável, pelo arquivo .rc.
# Windows e Linux: main.cpp usa o PNG embutido como ícone da janela.
if(APPLE)
    set(FOURCLIP_APP_ICON "${PROJECT_SOURCE_DIR}/resources/4clip.icns")
    target_sources(fourclip PRIVATE "${FOURCLIP_APP_ICON}")
    set_source_files_properties("${FOURCLIP_APP_ICON}" PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
elseif(WIN32)
    configure_file(resources/4clip.rc.in "${CMAKE_CURRENT_BINARY_DIR}/4clip.rc" @ONLY)
    target_sources(fourclip PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/4clip.rc")
    # Manifesto com activeCodePage UTF-8: logs e stderr com acentos certos (docs/BUILD.md).
    # Com o MSVC, um .manifest entre as fontes é embutido no executável pelo próprio CMake.
    target_sources(fourclip PRIVATE resources/4clip.manifest)
endif()
# Avisos de terceiros (licenças e oferta do código-fonte) em Contents/Resources.
include(cmake/ThirdPartyNotices.cmake)
fourclip_add_third_party_notices(fourclip)
fourclip_third_party_notices_name_for(fourclipui)

# Auxiliares que trocam o 4clip pela versão nova depois que ele fecha (src/update/ScriptUpdateInstaller).
qt_add_resources(fourclipui "update"
    PREFIX "/update"
    BASE resources/update
    FILES resources/update/install-macos.sh resources/update/install-linux.sh resources/update/install-windows.ps1
)

qt_add_resources(fourclip "branding"
    PREFIX "/branding"
    BASE resources
    FILES resources/fourclip-icon.png
)

# Traduções: o texto-fonte é pt_BR. Para outra língua, acrescente o .ts aqui
# e rode `cmake --build --preset macos --target update_translations`.
# -nounfinished: só tradução revisada vai para o .qm. O lupdate sugere sozinho (unfinished) o
# inglês de textos iguais em outras telas; sem isso, a sugestão iria ao ar sem revisão.
set(FOURCLIP_LRELEASE_OPTIONS -nounfinished)
# O motor libobs (fourclipobs) só existe com FOURCLIP_WITH_LIBOBS, mas os textos dele (falhas de saída,
# placeholders) vão para o operador: entram pelos arquivos, em qualquer build, para o
# update_translations do build sem libobs não os dar como sumidos.
file(GLOB FOURCLIP_OBS_TR_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/obs/*.cpp)
qt_add_translations(fourclip
    TS_FILES i18n/fourclip_en.ts
    SOURCE_TARGETS fourclip fourclipui meuhinario_library meuhinario_plugin biblia_plugin placar_plugin fourclip_plugin_packages fourclip_plugin_external fourclip_plugin_store
                   fourclip-plugin-pack
    SOURCES ${FOURCLIP_OBS_TR_SOURCES}
    LRELEASE_OPTIONS ${FOURCLIP_LRELEASE_OPTIONS}
)

include(GNUInstallDirs)
install(TARGETS fourclip
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
# Linux: atalho no menu de aplicativos e ícones no tema hicolor.
if(UNIX AND NOT APPLE)
    install(FILES resources/linux/io.fourclip.studio.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
    install(DIRECTORY resources/linux/icons/
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons)
endif()

# ---------------------------------------------------------------------------
# Testes
# ---------------------------------------------------------------------------
if(FOURCLIP_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
