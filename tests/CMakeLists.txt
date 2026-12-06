find_package(Qt6 REQUIRED COMPONENTS Test)

# Cada teste é um executável QtTest que linka direto na biblioteca fourclipui.
function(fourclip_add_test name)
    qt_add_executable(${name} ${name}.cpp FakeEngine.h)
    target_link_libraries(${name} PRIVATE fourclipui Qt6::Test)
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    set_target_properties(${name} PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    fourclip_set_compiler_options(${name})
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;FOURCLIP_NO_DEVICES=1")
endfunction()

fourclip_add_test(tst_switchercontroller)
fourclip_add_test(tst_licensedocument)
fourclip_add_test(tst_licensecontroller)
fourclip_add_test(tst_accountlogin)
fourclip_add_test(tst_signinlink)
fourclip_add_test(tst_transitionscontroller)
fourclip_add_test(tst_stingerpreload)
fourclip_add_test(tst_videocolor)
fourclip_add_test(tst_framefit)
fourclip_add_test(tst_transitions)
fourclip_add_test(tst_shortcutcontroller)
fourclip_add_test(tst_midimessage)
fourclip_add_test(tst_midicontroller)
fourclip_add_test(tst_overlaycontroller)
fourclip_add_test(tst_inputmodels)
fourclip_add_test(tst_outputcontroller)
fourclip_add_test(tst_inputscontroller)
fourclip_add_test(tst_cameracatalog)
fourclip_add_test(tst_streaminput)
fourclip_add_test(tst_inputsignals)
fourclip_add_test(tst_localnetworks)
fourclip_add_test(tst_browserinput)
fourclip_add_test(tst_browserinteraction)
fourclip_add_test(tst_portinuse)
# tst_portinuse ocupa a porta 9000 de verdade, e as portas sugeridas pulam porta ocupada.
set_tests_properties(tst_inputsignals tst_portinuse tst_inputscontroller PROPERTIES RESOURCE_LOCK listener_ports)
fourclip_add_test(tst_languagecontroller)
fourclip_add_test(tst_thirdpartynotices)
fourclip_add_test(tst_appmenucontroller)
fourclip_add_test(tst_logfile)
# THIRD-PARTY-NOTICES.txt dentro do 4clip.app, com as seções que o build escolheu (propriedades
# que fourclip_add_third_party_notices deixa no alvo fourclip).
if(APPLE)
    add_test(NAME bundle_has_third_party_notices
             COMMAND ${CMAKE_COMMAND}
                     "-DNOTICES=$<TARGET_BUNDLE_CONTENT_DIR:fourclip>/Resources/${FOURCLIP_THIRD_PARTY_NOTICES_NAME}"
                     "-DWITH_LIBOBS=$<TARGET_PROPERTY:fourclip,FOURCLIP_NOTICES_WITH_LIBOBS>"
                     "-DWITH_BROWSER=$<TARGET_PROPERTY:fourclip,FOURCLIP_NOTICES_WITH_BROWSER>"
                     -P "${CMAKE_CURRENT_SOURCE_DIR}/check-third-party-notices.cmake")
    # O script sozinho, nos casos que o build da máquina não cobre: Qt sem o SBOM de um
    # repositório, libobs sem navegador e FFmpeg sem a linha de configuração.
    add_test(NAME third_party_notices_script
             COMMAND ${CMAKE_COMMAND}
                     "-DSCRIPT=${PROJECT_SOURCE_DIR}/cmake/make-third-party-notices.sh"
                     "-DLICENSES=${PROJECT_SOURCE_DIR}/resources/licenses"
                     "-DQT_SBOM=$<TARGET_PROPERTY:fourclip,FOURCLIP_NOTICES_QT_SBOM>"
                     "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/third_party_notices_script"
                     "-DCHECK=${CMAKE_CURRENT_SOURCE_DIR}/check-third-party-notices.cmake"
                     -P "${CMAKE_CURRENT_SOURCE_DIR}/check-third-party-notices-script.cmake")
endif()
fourclip_add_test(tst_translationcontexts)
fourclip_add_test(tst_sequencecursor)
fourclip_add_test(tst_stillframe)
fourclip_add_test(tst_blackfade)
fourclip_add_test(tst_thumbnailtexture)
target_link_libraries(tst_thumbnailtexture PRIVATE Qt6::GuiPrivate) # QRhi sem placa (backend Null)
fourclip_add_test(tst_slidedeck)
fourclip_add_test(tst_slideconversion)
fourclip_add_test(tst_conversionprocess)
fourclip_add_test(tst_propertytabs)
fourclip_add_test(tst_layerrules)
fourclip_add_test(tst_triggercontroller)
fourclip_add_test(tst_placement)
fourclip_add_test(tst_projectserializer)
fourclip_add_test(tst_legacyairo)
fourclip_add_test(tst_presetscontroller)
fourclip_add_test(tst_projecttemplates)
fourclip_add_test(tst_templatepluginslots)
fourclip_add_test(tst_presetlink)
fourclip_add_test(tst_linkrelay)
fourclip_add_test(tst_mediarelocation)
fourclip_add_test(tst_mediapack)
fourclip_add_test(tst_missingmediacontroller)
fourclip_add_test(tst_streamingcontroller)
fourclip_add_test(tst_videosurface)
fourclip_add_test(tst_recordingcontroller)
fourclip_add_test(tst_groupscontroller)
fourclip_add_test(tst_inputselection)
fourclip_add_test(tst_filedrop)
fourclip_add_test(tst_loudnessmeter)
fourclip_add_test(tst_peaklimiter)
fourclip_add_test(tst_masterbusfeed)
fourclip_add_test(tst_programloudness)
fourclip_add_test(tst_mediacontroller)
fourclip_add_test(tst_thumbnailsizes)
fourclip_add_test(tst_thumbnailrotation)
fourclip_add_test(tst_outputhealth)
fourclip_add_test(tst_rundowncontroller)
fourclip_add_test(tst_rundowncueitems)
fourclip_add_test(tst_rundownitemsettings)
fourclip_add_test(tst_rundownschedule)
fourclip_add_test(tst_playlistcontroller)
fourclip_add_test(tst_smarttabs)
fourclip_add_test(tst_currenttab)
fourclip_add_test(tst_colorpicker)
fourclip_add_test(tst_streamconnectiontest)
fourclip_add_test(tst_workspacecontroller)
fourclip_add_test(tst_outputrouting)
fourclip_add_test(tst_externaloutputcontroller)

# Runtime do NDI de mentira (fakendi/): o completo e um "antigo", sem NDIlib_send_send_audio_v3.
# Cada um numa pasta própria do build, nunca num caminho que o app procura (no Windows, a import
# library ndi.lib também: as duas no mesmo lugar dariam dois alvos gerando o mesmo arquivo).
add_library(fourclip_fake_ndi SHARED fakendi/FakeNdiRuntime.cpp fakendi/FakeNdiRecords.h)
set_target_properties(fourclip_fake_ndi PROPERTIES OUTPUT_NAME ndi
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fakendi"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fakendi"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fakendi")
target_include_directories(fourclip_fake_ndi PRIVATE ${PROJECT_SOURCE_DIR}/src/ndi)
fourclip_set_compiler_options(fourclip_fake_ndi)
add_library(fourclip_fake_ndi_old SHARED fakendi/FakeNdiRuntime.cpp fakendi/FakeNdiRecords.h)
target_compile_definitions(fourclip_fake_ndi_old PRIVATE FOURCLIP_FAKE_NDI_WITHOUT_AUDIO_V3)
set_target_properties(fourclip_fake_ndi_old PROPERTIES OUTPUT_NAME ndi
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fakendi-old"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fakendi-old"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fakendi-old")
target_include_directories(fourclip_fake_ndi_old PRIVATE ${PROJECT_SOURCE_DIR}/src/ndi)
fourclip_set_compiler_options(fourclip_fake_ndi_old)

fourclip_add_test(tst_ndiruntime)
target_sources(tst_ndiruntime PRIVATE fakendi/FakeNdiControl.h fakendi/FakeNdiRecords.h)
target_compile_definitions(tst_ndiruntime PRIVATE
    FOURCLIP_FAKE_NDI="$<TARGET_FILE:fourclip_fake_ndi>"
    FOURCLIP_FAKE_NDI_OLD="$<TARGET_FILE:fourclip_fake_ndi_old>")
add_dependencies(tst_ndiruntime fourclip_fake_ndi fourclip_fake_ndi_old)

# Fila e thread de envio da saída NDI (NdiSendWorker, NdiSender) com o runtime falso.
fourclip_add_test(tst_ndisendworker)
target_sources(tst_ndisendworker PRIVATE fakendi/FakeNdiControl.h fakendi/FakeNdiRecords.h)
target_compile_definitions(tst_ndisendworker PRIVATE FOURCLIP_FAKE_NDI="$<TARGET_FILE:fourclip_fake_ndi>")
add_dependencies(tst_ndisendworker fourclip_fake_ndi)

# Input NDI sem a libobs: o domínio (NdiSource) e a busca e a recepção (NdiFinder, NdiDiscovery,
# NdiReceiver) com o runtime falso.
fourclip_add_test(tst_ndisource)
# Aba NDI do Adicionar input: a procura ligada pela tela e a lista de fontes (FakeEngine).
fourclip_add_test(tst_ndidiscoverycontroller)
fourclip_add_test(tst_ndireceive)
target_sources(tst_ndireceive PRIVATE fakendi/FakeNdiControl.h fakendi/FakeNdiRecords.h)
target_compile_definitions(tst_ndireceive PRIVATE FOURCLIP_FAKE_NDI="$<TARGET_FILE:fourclip_fake_ndi>")
add_dependencies(tst_ndireceive fourclip_fake_ndi)

fourclip_add_test(tst_multiviewcontroller)
fourclip_add_test(tst_multiviewmeters)
fourclip_add_test(tst_inputmeterfeed)
fourclip_add_test(tst_simulatedinputmeters)
fourclip_add_test(tst_audiovideosettings)
fourclip_add_test(tst_audiobusmixes)
fourclip_add_test(tst_masterlimiter)
fourclip_add_test(tst_newinputaudio)
fourclip_add_test(tst_audiobuses)
fourclip_add_test(tst_audiochannels)
fourclip_add_test(tst_audioinputs)
fourclip_add_test(tst_inputaudiostate)
fourclip_add_test(tst_computeroutput)
fourclip_add_test(tst_busoutputuse)
fourclip_add_test(tst_audiooutputs)
fourclip_add_test(tst_headphonessolo)
fourclip_add_test(tst_apiaudio)
fourclip_add_test(tst_apitransitions)
fourclip_add_test(tst_apppreferences)
fourclip_add_test(tst_themepreference)
fourclip_add_test(tst_apifunctions)
fourclip_add_test(tst_apiservers)
fourclip_add_test(tst_apicontroller)
fourclip_add_test(tst_apitokens)
fourclip_add_test(tst_secretencoding)
fourclip_add_test(tst_apipermissions)
fourclip_add_test(tst_apipairing)
fourclip_add_test(tst_obswebsocketprotocol)
fourclip_add_test(tst_obswebsocketserver)
fourclip_add_test(tst_apiobswebsocketchannel)
fourclip_add_test(tst_pluginregistry)
fourclip_add_test(tst_plugindrafts)
fourclip_add_test(tst_pluginwebpages)
fourclip_add_test(tst_webhooks)
fourclip_add_test(tst_webhookdelivery)
fourclip_add_test(tst_webhookevents)
fourclip_add_test(tst_webhookreliability)
fourclip_add_test(tst_pluginevents)
fourclip_add_test(tst_pluginwebhooks)
fourclip_add_test(tst_multicorder)
fourclip_add_test(tst_multicorderedges)
fourclip_add_test(tst_wavwriter)
fourclip_add_test(tst_replaycontroller)
fourclip_add_test(tst_trainingmode)
fourclip_add_test(tst_tourcontroller)
fourclip_add_test(tst_tourdoforme)
fourclip_add_test(tst_tourdialogguide)
fourclip_add_test(tst_tourdialoghint)
fourclip_add_test(tst_onboardingcontroller)
fourclip_add_test(tst_performancetest)
fourclip_add_test(tst_draftpreview)
fourclip_add_test(tst_draftmedia)
fourclip_add_test(tst_sigv4)
fourclip_add_test(tst_s3config)
fourclip_add_test(tst_s3upload)
fourclip_add_test(tst_uploadqueue)
fourclip_add_test(tst_bandwidthlimiter)
fourclip_add_test(tst_cloudupload)
fourclip_add_test(tst_updatefeed)
fourclip_add_test(tst_updatecontroller)
fourclip_add_test(tst_updateendtoend)
fourclip_add_test(tst_updatescripts)
fourclip_add_test(tst_updatepipeline)
target_compile_definitions(tst_updatepipeline PRIVATE FOURCLIP_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
fourclip_add_test(tst_driveupload)
fourclip_add_test(tst_cloudfeed)
fourclip_add_test(tst_cloudsettings)
fourclip_add_test(tst_qrcode)
fourclip_add_test(tst_apisnapshots)
fourclip_add_test(tst_thumbnailhost)
fourclip_add_test(tst_stalltally)
fourclip_add_test(tst_apiannouncement)
fourclip_add_test(tst_apiplugins)
fourclip_add_test(tst_assistantcatalog)
fourclip_add_test(tst_assistantcontroller)
fourclip_add_test(tst_claudeclient)
fourclip_add_test(tst_apiitemsteps)
fourclip_add_test(tst_apiidentity)

# O QR gerado pelo 4clip lido pelo leitor do macOS (CIDetector, CoreImage): Objective-C++, só macOS.
if(APPLE)
    enable_language(OBJCXX)
    set(CMAKE_OBJCXX_STANDARD 20)
    set(CMAKE_OBJCXX_STANDARD_REQUIRED ON)
    qt_add_executable(tst_qrdecode tst_qrdecode.mm)
    target_link_libraries(tst_qrdecode PRIVATE fourclipui Qt6::Test "-framework CoreImage" "-framework Foundation")
    set_target_properties(tst_qrdecode PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    fourclip_set_compiler_options(tst_qrdecode)
    add_test(NAME tst_qrdecode COMMAND tst_qrdecode)
    set_tests_properties(tst_qrdecode PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;FOURCLIP_NO_DEVICES=1")

    # A saída do 4clip quando o CEF tirou o tratador de links (UrlEventHandlerGuard).
    qt_add_executable(tst_urleventhandlerguard tst_urleventhandlerguard.mm)
    target_link_libraries(tst_urleventhandlerguard PRIVATE fourclipui Qt6::Test "-framework CoreServices" "-framework Foundation")
    set_target_properties(tst_urleventhandlerguard PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    fourclip_set_compiler_options(tst_urleventhandlerguard)
    add_test(NAME tst_urleventhandlerguard COMMAND tst_urleventhandlerguard)

    # Bonjour de verdade: anuncia e acha o _fourclip._tcp pelo próprio dns_sd (só na máquina).
    fourclip_add_test(tst_macbonjour)
endif()

# Tradução de teste embutida em :/test-i18n (só para tst_languagecontroller).
qt_add_lrelease(tst_languagecontroller
    TS_FILES fixtures/fourclip_en.ts
    QM_FILES_OUTPUT_VARIABLE fourclip_test_qm_files
)
set_source_files_properties(${fourclip_test_qm_files} PROPERTIES QT_RESOURCE_ALIAS fourclip_en.qm)
qt_add_resources(tst_languagecontroller "test_translations"
    PREFIX "/test-i18n"
    FILES ${fourclip_test_qm_files}
)

# O fourclip_en de verdade (o mesmo .ts do app) em :/app-i18n, para tst_translationcontexts conferir
# que o contexto gravado pelo lupdate é o que o tr() procura ao rodar.
qt_add_lrelease(tst_translationcontexts
    TS_FILES ${PROJECT_SOURCE_DIR}/i18n/fourclip_en.ts
    QM_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/app-i18n
    QM_FILES_OUTPUT_VARIABLE fourclip_app_qm_files
    OPTIONS ${FOURCLIP_LRELEASE_OPTIONS}
)
set_source_files_properties(${fourclip_app_qm_files} PROPERTIES QT_RESOURCE_ALIAS fourclip_en.qm)
qt_add_resources(tst_translationcontexts "app_translations"
    PREFIX "/app-i18n"
    FILES ${fourclip_app_qm_files}
)
# A guarda contra tr() livre lê os fontes de src/ e plugins/; o caso das sugestões lê o .ts.
target_compile_definitions(tst_translationcontexts PRIVATE FOURCLIP_SOURCE_DIR="${PROJECT_SOURCE_DIR}")

# Build com libobs: o .app precisa levar os programas auxiliares da libobs (gravar usa o
# obs-ffmpeg-mux). Falha se o empacotamento deixar algum de fora.
# Só no macOS por enquanto: os testes com a libobs de verdade são .app (MACOSX_BUNDLE) e usam
# CFFIXED_USER_HOME. No Windows e no Linux o pacote é conferido pelo teste de fumaça do CI
# (jobs windows e linux do .github/workflows/build.yml), que abre o 4clip com a libobs.
if(FOURCLIP_WITH_LIBOBS AND APPLE)
    # MultiCorder e replay com a libobs de verdade: o teste é um .app com a libobs dentro
    # (Contents/Frameworks, PlugIns e o obs-ffmpeg-mux), como o 4clip. Pula se ela não iniciar.
    qt_add_executable(tst_obscaptures MACOSX_BUNDLE tst_obscaptures.cpp)
    target_link_libraries(tst_obscaptures PRIVATE fourclipobs Qt6::Test)
    fourclip_set_compiler_options(tst_obscaptures)
    fourclip_bundle_libobs(tst_obscaptures)
    add_test(NAME tst_obscaptures COMMAND tst_obscaptures)
    # CFFIXED_USER_HOME: as pastas "do usuário" (configuração dos módulos da libobs) ficam no build.
    set_tests_properties(tst_obscaptures PROPERTIES TIMEOUT 120 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;FOURCLIP_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Saída NDI pelo ObsEngine com a libobs de verdade e o runtime falso do NDI (fakendi/): program
    # em UYVY, input em BGRA, troca de fonte sem refazer o sender, troca de formato no ar, áudio
    # do Master e input apagado.
    qt_add_executable(tst_obsndi MACOSX_BUNDLE tst_obsndi.cpp fakendi/FakeNdiControl.h fakendi/FakeNdiRecords.h)
    target_link_libraries(tst_obsndi PRIVATE fourclipobs Qt6::Test)
    target_include_directories(tst_obsndi PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    fourclip_set_compiler_options(tst_obsndi)
    target_compile_definitions(tst_obsndi PRIVATE FOURCLIP_FAKE_NDI="$<TARGET_FILE:fourclip_fake_ndi>")
    add_dependencies(tst_obsndi fourclip_fake_ndi)
    fourclip_bundle_libobs(tst_obsndi)
    add_test(NAME tst_obsndi COMMAND tst_obsndi)
    set_tests_properties(tst_obsndi PROPERTIES TIMEOUT 120 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;FOURCLIP_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Input NDI pelo ObsEngine com a libobs de verdade e o runtime falso do NDI: sinal pelo
    # contador, som só com "Receber o áudio da fonte", quadros devolvidos, tally e busca de fontes.
    qt_add_executable(tst_obsndiinput MACOSX_BUNDLE tst_obsndiinput.cpp fakendi/FakeNdiControl.h fakendi/FakeNdiRecords.h)
    target_link_libraries(tst_obsndiinput PRIVATE fourclipobs Qt6::Test)
    target_include_directories(tst_obsndiinput PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    fourclip_set_compiler_options(tst_obsndiinput)
    target_compile_definitions(tst_obsndiinput PRIVATE FOURCLIP_FAKE_NDI="$<TARGET_FILE:fourclip_fake_ndi>")
    add_dependencies(tst_obsndiinput fourclip_fake_ndi)
    fourclip_bundle_libobs(tst_obsndiinput)
    add_test(NAME tst_obsndiinput COMMAND tst_obsndiinput)
    set_tests_properties(tst_obsndiinput PROPERTIES TIMEOUT 120 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;FOURCLIP_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # NDI de verdade, manual (FOURCLIP_NDI_REAL=1; sem isso pula): a saída do program achada e
    # recebida pela libndi instalada (NDI Tools) e um sender de teste entrando num input NDI.
    qt_add_executable(tst_obsndireal MACOSX_BUNDLE tst_obsndireal.cpp)
    target_link_libraries(tst_obsndireal PRIVATE fourclipobs Qt6::Test)
    fourclip_set_compiler_options(tst_obsndireal)
    fourclip_bundle_libobs(tst_obsndireal)
    add_test(NAME tst_obsndireal COMMAND tst_obsndireal)
    set_tests_properties(tst_obsndireal PROPERTIES TIMEOUT 120 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;FOURCLIP_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # MultiCorder de input só de áudio (WAV) com a libobs de verdade: o vídeo com som da pasta
    # fixtures no program, gravado pela fonte de mídia.
    qt_add_executable(tst_obsaudioiso MACOSX_BUNDLE tst_obsaudioiso.cpp)
    target_link_libraries(tst_obsaudioiso PRIVATE fourclipobs Qt6::Test)
    fourclip_set_compiler_options(tst_obsaudioiso)
    target_compile_definitions(tst_obsaudioiso PRIVATE FOURCLIP_TEST_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/fixtures")
    fourclip_bundle_libobs(tst_obsaudioiso)
    add_test(NAME tst_obsaudioiso COMMAND tst_obsaudioiso)
    set_tests_properties(tst_obsaudioiso PROPERTIES TIMEOUT 120 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;FOURCLIP_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Prévia do "Adicionar input" com a libobs de verdade (mesmo empacotamento do anterior).
    qt_add_executable(tst_obsdraftpreview MACOSX_BUNDLE tst_obsdraftpreview.cpp)
    target_link_libraries(tst_obsdraftpreview PRIVATE fourclipobs Qt6::Test)
    fourclip_set_compiler_options(tst_obsdraftpreview)
    # Vídeo curto (azul, com som) para o caso de vídeo e o de isolamento do áudio.
    target_compile_definitions(tst_obsdraftpreview PRIVATE
        FOURCLIP_TEST_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/fixtures")
    fourclip_bundle_libobs(tst_obsdraftpreview)
    add_test(NAME tst_obsdraftpreview COMMAND tst_obsdraftpreview)
    set_tests_properties(tst_obsdraftpreview PROPERTIES TIMEOUT 60 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;FOURCLIP_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Enquadramento da fonte de vídeo (Ajustar, Preencher, Esticar, Tamanho original), com o vídeo curto.
    qt_add_executable(tst_obsframefit MACOSX_BUNDLE tst_obsframefit.cpp)
    target_link_libraries(tst_obsframefit PRIVATE fourclipobs Qt6::Test)
    fourclip_set_compiler_options(tst_obsframefit)
    target_compile_definitions(tst_obsframefit PRIVATE
        FOURCLIP_TEST_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/fixtures")
    fourclip_bundle_libobs(tst_obsframefit)
    add_test(NAME tst_obsframefit COMMAND tst_obsframefit)
    set_tests_properties(tst_obsframefit PROPERTIES TIMEOUT 60 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;FOURCLIP_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Mídia de um input Vídeo no ar (Repetir na mesma fonte), com o mesmo vídeo curto.
    qt_add_executable(tst_obsmedia MACOSX_BUNDLE tst_obsmedia.cpp)
    target_link_libraries(tst_obsmedia PRIVATE fourclipobs Qt6::Test)
    fourclip_set_compiler_options(tst_obsmedia)
    target_compile_definitions(tst_obsmedia PRIVATE
        FOURCLIP_TEST_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/fixtures")
    fourclip_bundle_libobs(tst_obsmedia)
    add_test(NAME tst_obsmedia COMMAND tst_obsmedia)
    set_tests_properties(tst_obsmedia PROPERTIES TIMEOUT 60 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;FOURCLIP_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # "Sempre ligado" com a libobs de verdade: o som de um vídeo fora do program no Master.
    qt_add_executable(tst_obsalwayson MACOSX_BUNDLE tst_obsalwayson.cpp)
    target_link_libraries(tst_obsalwayson PRIVATE fourclipobs Qt6::Test)
    fourclip_set_compiler_options(tst_obsalwayson)
    target_compile_definitions(tst_obsalwayson PRIVATE
        FOURCLIP_TEST_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/fixtures")
    fourclip_bundle_libobs(tst_obsalwayson)
    add_test(NAME tst_obsalwayson COMMAND tst_obsalwayson)
    set_tests_properties(tst_obsalwayson PROPERTIES TIMEOUT 60 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;FOURCLIP_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Input Stream (SRT) com a libobs de verdade, só em 127.0.0.1: o program sai por uma
    # ffmpeg_output e volta por um input Stream (caller e listener, senha, queda e volta).
    qt_add_executable(tst_obsstream MACOSX_BUNDLE tst_obsstream.cpp)
    target_link_libraries(tst_obsstream PRIVATE fourclipobs Qt6::Test Qt6::Network)
    fourclip_set_compiler_options(tst_obsstream)
    fourclip_bundle_libobs(tst_obsstream)
    add_test(NAME tst_obsstream COMMAND tst_obsstream)
    set_tests_properties(tst_obsstream PROPERTIES TIMEOUT 240 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;FOURCLIP_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Fontes que seguram porta ou câmera esperam a libobs soltá-las (crash ao encerrar o tour).
    qt_add_executable(tst_obssourcerelease MACOSX_BUNDLE tst_obssourcerelease.cpp)
    target_link_libraries(tst_obssourcerelease PRIVATE fourclipobs Qt6::Test)
    fourclip_set_compiler_options(tst_obssourcerelease)
    fourclip_bundle_libobs(tst_obssourcerelease)
    add_test(NAME tst_obssourcerelease COMMAND tst_obssourcerelease)
    set_tests_properties(tst_obssourcerelease PROPERTIES TIMEOUT 60 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;FOURCLIP_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Buses e fones com a libobs de verdade: raw callback de cada mixagem num anel, com portas
    # de saída falsas (nunca toca som). Vídeo com som da pasta fixtures no program.
    qt_add_executable(tst_obsaudio MACOSX_BUNDLE tst_obsaudio.cpp)
    target_link_libraries(tst_obsaudio PRIVATE fourclipobs Qt6::Test Qt6::Network)
    fourclip_set_compiler_options(tst_obsaudio)
    target_compile_definitions(tst_obsaudio PRIVATE FOURCLIP_TEST_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/fixtures")
    fourclip_bundle_libobs(tst_obsaudio)
    add_test(NAME tst_obsaudio COMMAND tst_obsaudio)
    set_tests_properties(tst_obsaudio PROPERTIES TIMEOUT 60 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;FOURCLIP_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Medidores por input com a libobs de verdade: vídeo com som no program, título sem som.
    qt_add_executable(tst_obsinputmeters MACOSX_BUNDLE tst_obsinputmeters.cpp)
    target_link_libraries(tst_obsinputmeters PRIVATE fourclipobs Qt6::Test)
    fourclip_set_compiler_options(tst_obsinputmeters)
    target_compile_definitions(tst_obsinputmeters PRIVATE FOURCLIP_TEST_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/fixtures")
    fourclip_bundle_libobs(tst_obsinputmeters)
    add_test(NAME tst_obsinputmeters COMMAND tst_obsinputmeters)
    set_tests_properties(tst_obsinputmeters PROPERTIES TIMEOUT 60 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;FOURCLIP_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Teste de desempenho com a libobs de verdade: um formato curto, mede e solta tudo.
    qt_add_executable(tst_obsperformance MACOSX_BUNDLE tst_obsperformance.cpp)
    target_link_libraries(tst_obsperformance PRIVATE fourclipobs Qt6::Test)
    fourclip_set_compiler_options(tst_obsperformance)
    fourclip_bundle_libobs(tst_obsperformance)
    add_test(NAME tst_obsperformance COMMAND tst_obsperformance)
    set_tests_properties(tst_obsperformance PROPERTIES TIMEOUT 90 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;FOURCLIP_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Lote Vídeo com a libobs de verdade: espaço e faixa de cor no obs_video_info e a escala na
    # GPU, com o filtro do preset, do encoder da transmissão em outra resolução.
    qt_add_executable(tst_obsvideo MACOSX_BUNDLE tst_obsvideo.cpp)
    target_link_libraries(tst_obsvideo PRIVATE fourclipobs Qt6::Test)
    fourclip_set_compiler_options(tst_obsvideo)
    fourclip_bundle_libobs(tst_obsvideo)
    add_test(NAME tst_obsvideo COMMAND tst_obsvideo)
    set_tests_properties(tst_obsvideo PROPERTIES TIMEOUT 60 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;FOURCLIP_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Transmissão com a libobs de verdade para um RTMP local (ffmpeg -listen; sem ffmpeg, pula).
    qt_add_executable(tst_obsstreamer MACOSX_BUNDLE tst_obsstreamer.cpp)
    target_link_libraries(tst_obsstreamer PRIVATE fourclipobs Qt6::Test Qt6::Network)
    fourclip_set_compiler_options(tst_obsstreamer)
    fourclip_bundle_libobs(tst_obsstreamer)
    add_test(NAME tst_obsstreamer COMMAND tst_obsstreamer)
    set_tests_properties(tst_obsstreamer PROPERTIES TIMEOUT 90 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;FOURCLIP_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Transições com a libobs de verdade: Wipe com direção, Merge, Stinger (vídeo com alfa feito
    # pelo ffmpeg no próprio teste; sem ffmpeg esses casos pulam) e a queda para Fade.
    qt_add_executable(tst_obstransitions MACOSX_BUNDLE tst_obstransitions.cpp)
    target_link_libraries(tst_obstransitions PRIVATE fourclipobs Qt6::Test)
    fourclip_set_compiler_options(tst_obstransitions)
    fourclip_bundle_libobs(tst_obstransitions)
    add_test(NAME tst_obstransitions COMMAND tst_obstransitions)
    set_tests_properties(tst_obstransitions PROPERTIES TIMEOUT 120 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;FOURCLIP_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Snapshot JPEG da API (GET /api/v1/snapshot) pelas miniaturas da libobs de verdade.
    qt_add_executable(tst_obssnapshot MACOSX_BUNDLE tst_obssnapshot.cpp)
    target_link_libraries(tst_obssnapshot PRIVATE fourclipobs Qt6::Test)
    fourclip_set_compiler_options(tst_obssnapshot)
    fourclip_bundle_libobs(tst_obssnapshot)
    add_test(NAME tst_obssnapshot COMMAND tst_obssnapshot)
    set_tests_properties(tst_obssnapshot PROPERTIES TIMEOUT 60 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;FOURCLIP_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Lower third do input Título: só a faixa embaixo, resto transparente; como overlay, a
    # câmera aparece acima da faixa (tela cheia continua cobrindo), pelas miniaturas do ObsEngine.
    qt_add_executable(tst_obslowerthird MACOSX_BUNDLE tst_obslowerthird.cpp)
    target_link_libraries(tst_obslowerthird PRIVATE fourclipobs Qt6::Test)
    fourclip_set_compiler_options(tst_obslowerthird)
    fourclip_bundle_libobs(tst_obslowerthird)
    add_test(NAME tst_obslowerthird COMMAND tst_obslowerthird)
    set_tests_properties(tst_obslowerthird PROPERTIES TIMEOUT 60 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;FOURCLIP_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Quadro cru do conta-gotas (sem os filtros da aba Imagem), pelo ObsEngine.
    qt_add_executable(tst_obsinputframe MACOSX_BUNDLE tst_obsinputframe.cpp)
    target_link_libraries(tst_obsinputframe PRIVATE fourclipobs Qt6::Test)
    fourclip_set_compiler_options(tst_obsinputframe)
    fourclip_bundle_libobs(tst_obsinputframe)
    add_test(NAME tst_obsinputframe COMMAND tst_obsinputframe)
    set_tests_properties(tst_obsinputframe PROPERTIES TIMEOUT 60 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;FOURCLIP_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Imagens paradas (ObsFrameSource): quadro de plugin em memória e em arquivo, troca com o input
    # fora de tela e a Lista andando, pelas miniaturas do ObsEngine.
    qt_add_executable(tst_obsstillframes MACOSX_BUNDLE tst_obsstillframes.cpp)
    target_link_libraries(tst_obsstillframes PRIVATE fourclipobs Qt6::Test)
    fourclip_set_compiler_options(tst_obsstillframes)
    fourclip_bundle_libobs(tst_obsstillframes)
    add_test(NAME tst_obsstillframes COMMAND tst_obsstillframes)
    set_tests_properties(tst_obsstillframes PROPERTIES TIMEOUT 60 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;FOURCLIP_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # FTB pelo canal da libobs (ObsBlackFade): cobre e descobre o program, e anda com a thread
    # do Qt parada.
    qt_add_executable(tst_obsfadetoblack MACOSX_BUNDLE tst_obsfadetoblack.cpp)
    target_link_libraries(tst_obsfadetoblack PRIVATE fourclipobs Qt6::Test)
    fourclip_set_compiler_options(tst_obsfadetoblack)
    fourclip_bundle_libobs(tst_obsfadetoblack)
    add_test(NAME tst_obsfadetoblack COMMAND tst_obsfadetoblack)
    set_tests_properties(tst_obsfadetoblack PROPERTIES TIMEOUT 60 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;FOURCLIP_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Input Navegador e páginas de plugin com o obs-browser + CEF do OBS.app, pelo ObsEngine:
    # pixels de uma página local, overlay transparente, recarregar, WebPage de plugin (servidor
    # em 127.0.0.1), o panel.html do Meu Hinário pelo PanelServer e fechar o motor com páginas
    # abertas sem travar.
    if(FOURCLIP_WITH_BROWSER)
        qt_add_executable(tst_obsbrowser MACOSX_BUNDLE tst_obsbrowser.cpp)
        target_link_libraries(tst_obsbrowser PRIVATE fourclipobs meuhinario_plugin Qt6::Test Qt6::Network)
        fourclip_set_compiler_options(tst_obsbrowser)
        fourclip_bundle_libobs(tst_obsbrowser)
        fourclip_bundle_obs_browser(tst_obsbrowser)
        add_test(NAME tst_obsbrowser COMMAND tst_obsbrowser)
        set_tests_properties(tst_obsbrowser PROPERTIES TIMEOUT 120 ENVIRONMENT
            "QT_QPA_PLATFORM=offscreen;FOURCLIP_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

        # "Áudio da página": tom do WebAudio de uma página local até o medidor da fonte e a
        # mixagem do Master (porta de teste, nunca toca); desligado e fora do ar, silêncio.
        qt_add_executable(tst_obsbrowseraudio MACOSX_BUNDLE tst_obsbrowseraudio.cpp)
        target_link_libraries(tst_obsbrowseraudio PRIVATE fourclipobs Qt6::Test)
        fourclip_set_compiler_options(tst_obsbrowseraudio)
        fourclip_bundle_libobs(tst_obsbrowseraudio)
        fourclip_bundle_obs_browser(tst_obsbrowseraudio)
        add_test(NAME tst_obsbrowseraudio COMMAND tst_obsbrowseraudio)
        set_tests_properties(tst_obsbrowseraudio PROPERTIES TIMEOUT 120 ENVIRONMENT
            "QT_QPA_PLATFORM=offscreen;FOURCLIP_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

        # Medida manual do custo das páginas (CPU e memória com N páginas animadas), fora do
        # ctest e do build padrão: cmake --build <build> --target bench_obsbrowserload.
        qt_add_executable(bench_obsbrowserload MACOSX_BUNDLE bench_obsbrowserload.cpp)
        set_target_properties(bench_obsbrowserload PROPERTIES EXCLUDE_FROM_ALL TRUE)
        target_link_libraries(bench_obsbrowserload PRIVATE fourclipobs Qt6::Gui)
        fourclip_set_compiler_options(bench_obsbrowserload)
        fourclip_bundle_libobs(bench_obsbrowserload)
        fourclip_bundle_obs_browser(bench_obsbrowserload)
    endif()

    foreach(helper IN LISTS FOURCLIP_OBS_HELPERS)
        add_test(NAME bundle_has_${helper}
                 COMMAND test -x "$<TARGET_BUNDLE_CONTENT_DIR:fourclip>/MacOS/${helper}")
    endforeach()
endif()
add_subdirectory(plugins)

# Plugins instalados (App.externalPlugins e App.pluginStore) com o plugin de exemplo de verdade:
# o executável, o plugin.json e o pacote que o build monta (exemplo-externo-pacote).
foreach(test tst_externalplugins tst_pluginstore)
    fourclip_add_test(${test})
    target_sources(${test} PRIVATE InstalledPluginsFixture.h)
    target_compile_definitions(${test} PRIVATE
        FOURCLIP_EXEMPLO_EXE="$<TARGET_FILE:fourclip-plugin-exemplo>"
        FOURCLIP_EXEMPLO_MANIFEST="${PROJECT_SOURCE_DIR}/plugins/exemplo-externo/plugin.json"
        FOURCLIP_EXEMPLO_PACKAGE="${CMAKE_BINARY_DIR}/plugins/exemplo-externo/exemplo-externo.fourclipplugin")
    add_dependencies(${test} fourclip-plugin-exemplo exemplo-externo-pacote)
endforeach()

# Compila todos os arquivos QML do módulo: um erro em qualquer um impede a janela de abrir.
fourclip_add_test(tst_qmlfiles)
target_link_libraries(tst_qmlfiles PRIVATE fourclipuiplugin Qt6::Qml)
