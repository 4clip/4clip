find_package(Qt6 REQUIRED COMPONENTS Test)

# Cada teste é um executável QtTest que linka direto na biblioteca airoui.
function(airo_add_test name)
    qt_add_executable(${name} ${name}.cpp FakeEngine.h)
    target_link_libraries(${name} PRIVATE airoui Qt6::Test)
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    set_target_properties(${name} PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    airo_set_compiler_options(${name})
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;AIRO_NO_DEVICES=1")
endfunction()

airo_add_test(tst_switchercontroller)
airo_add_test(tst_licensedocument)
airo_add_test(tst_licensecontroller)
airo_add_test(tst_accountlogin)
airo_add_test(tst_transitionscontroller)
airo_add_test(tst_stingerpreload)
airo_add_test(tst_videocolor)
airo_add_test(tst_framefit)
airo_add_test(tst_transitions)
airo_add_test(tst_shortcutcontroller)
airo_add_test(tst_midimessage)
airo_add_test(tst_midicontroller)
airo_add_test(tst_overlaycontroller)
airo_add_test(tst_inputmodels)
airo_add_test(tst_outputcontroller)
airo_add_test(tst_inputscontroller)
airo_add_test(tst_streaminput)
airo_add_test(tst_inputsignals)
airo_add_test(tst_localnetworks)
airo_add_test(tst_browserinput)
airo_add_test(tst_browserinteraction)
airo_add_test(tst_portinuse)
# tst_portinuse ocupa a porta 9000 de verdade, e as portas sugeridas pulam porta ocupada.
set_tests_properties(tst_inputsignals tst_portinuse tst_inputscontroller PROPERTIES RESOURCE_LOCK listener_ports)
airo_add_test(tst_languagecontroller)
airo_add_test(tst_thirdpartynotices)
airo_add_test(tst_appmenucontroller)
# THIRD-PARTY-NOTICES.txt dentro do Airo.app, com as seções que o build escolheu (propriedades
# que airo_add_third_party_notices deixa no alvo airo).
if(APPLE)
    add_test(NAME bundle_has_third_party_notices
             COMMAND ${CMAKE_COMMAND}
                     "-DNOTICES=$<TARGET_BUNDLE_CONTENT_DIR:airo>/Resources/${AIRO_THIRD_PARTY_NOTICES_NAME}"
                     "-DWITH_LIBOBS=$<TARGET_PROPERTY:airo,AIRO_NOTICES_WITH_LIBOBS>"
                     "-DWITH_BROWSER=$<TARGET_PROPERTY:airo,AIRO_NOTICES_WITH_BROWSER>"
                     -P "${CMAKE_CURRENT_SOURCE_DIR}/check-third-party-notices.cmake")
    # O script sozinho, nos casos que o build da máquina não cobre: Qt sem o SBOM de um
    # repositório, libobs sem navegador e FFmpeg sem a linha de configuração.
    add_test(NAME third_party_notices_script
             COMMAND ${CMAKE_COMMAND}
                     "-DSCRIPT=${PROJECT_SOURCE_DIR}/cmake/make-third-party-notices.sh"
                     "-DLICENSES=${PROJECT_SOURCE_DIR}/resources/licenses"
                     "-DQT_SBOM=$<TARGET_PROPERTY:airo,AIRO_NOTICES_QT_SBOM>"
                     "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/third_party_notices_script"
                     "-DCHECK=${CMAKE_CURRENT_SOURCE_DIR}/check-third-party-notices.cmake"
                     -P "${CMAKE_CURRENT_SOURCE_DIR}/check-third-party-notices-script.cmake")
endif()
airo_add_test(tst_translationcontexts)
airo_add_test(tst_sequencecursor)
airo_add_test(tst_slidedeck)
airo_add_test(tst_propertytabs)
airo_add_test(tst_layerrules)
airo_add_test(tst_triggercontroller)
airo_add_test(tst_placement)
airo_add_test(tst_projectserializer)
airo_add_test(tst_presetscontroller)
airo_add_test(tst_projecttemplates)
airo_add_test(tst_templatepluginslots)
airo_add_test(tst_presetlink)
airo_add_test(tst_linkrelay)
airo_add_test(tst_mediarelocation)
airo_add_test(tst_mediapack)
airo_add_test(tst_missingmediacontroller)
airo_add_test(tst_streamingcontroller)
airo_add_test(tst_videosurface)
airo_add_test(tst_recordingcontroller)
airo_add_test(tst_groupscontroller)
airo_add_test(tst_inputselection)
airo_add_test(tst_loudnessmeter)
airo_add_test(tst_peaklimiter)
airo_add_test(tst_masterbusfeed)
airo_add_test(tst_programloudness)
airo_add_test(tst_mediacontroller)
airo_add_test(tst_outputhealth)
airo_add_test(tst_rundowncontroller)
airo_add_test(tst_rundowncueitems)
airo_add_test(tst_playlistcontroller)
airo_add_test(tst_smarttabs)
airo_add_test(tst_currenttab)
airo_add_test(tst_colorpicker)
airo_add_test(tst_streamconnectiontest)
airo_add_test(tst_workspacecontroller)
airo_add_test(tst_outputrouting)
airo_add_test(tst_externaloutputcontroller)

# Runtime do NDI de mentira (fakendi/): o completo e um "antigo", sem NDIlib_send_send_audio_v3.
# Cada um numa pasta própria do build, nunca num caminho que o app procura (no Windows, a import
# library ndi.lib também: as duas no mesmo lugar dariam dois alvos gerando o mesmo arquivo).
add_library(airo_fake_ndi SHARED fakendi/FakeNdiRuntime.cpp fakendi/FakeNdiRecords.h)
set_target_properties(airo_fake_ndi PROPERTIES OUTPUT_NAME ndi
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fakendi"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fakendi"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fakendi")
target_include_directories(airo_fake_ndi PRIVATE ${PROJECT_SOURCE_DIR}/src/ndi)
airo_set_compiler_options(airo_fake_ndi)
add_library(airo_fake_ndi_old SHARED fakendi/FakeNdiRuntime.cpp fakendi/FakeNdiRecords.h)
target_compile_definitions(airo_fake_ndi_old PRIVATE AIRO_FAKE_NDI_WITHOUT_AUDIO_V3)
set_target_properties(airo_fake_ndi_old PROPERTIES OUTPUT_NAME ndi
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fakendi-old"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fakendi-old"
    ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/fakendi-old")
target_include_directories(airo_fake_ndi_old PRIVATE ${PROJECT_SOURCE_DIR}/src/ndi)
airo_set_compiler_options(airo_fake_ndi_old)

airo_add_test(tst_ndiruntime)
target_sources(tst_ndiruntime PRIVATE fakendi/FakeNdiControl.h fakendi/FakeNdiRecords.h)
target_compile_definitions(tst_ndiruntime PRIVATE
    AIRO_FAKE_NDI="$<TARGET_FILE:airo_fake_ndi>"
    AIRO_FAKE_NDI_OLD="$<TARGET_FILE:airo_fake_ndi_old>")
add_dependencies(tst_ndiruntime airo_fake_ndi airo_fake_ndi_old)

# Fila e thread de envio da saída NDI (NdiSendWorker, NdiSender) com o runtime falso.
airo_add_test(tst_ndisendworker)
target_sources(tst_ndisendworker PRIVATE fakendi/FakeNdiControl.h fakendi/FakeNdiRecords.h)
target_compile_definitions(tst_ndisendworker PRIVATE AIRO_FAKE_NDI="$<TARGET_FILE:airo_fake_ndi>")
add_dependencies(tst_ndisendworker airo_fake_ndi)

# Input NDI sem a libobs: o domínio (NdiSource) e a busca e a recepção (NdiFinder, NdiDiscovery,
# NdiReceiver) com o runtime falso.
airo_add_test(tst_ndisource)
# Aba NDI do Adicionar input: a procura ligada pela tela e a lista de fontes (FakeEngine).
airo_add_test(tst_ndidiscoverycontroller)
airo_add_test(tst_ndireceive)
target_sources(tst_ndireceive PRIVATE fakendi/FakeNdiControl.h fakendi/FakeNdiRecords.h)
target_compile_definitions(tst_ndireceive PRIVATE AIRO_FAKE_NDI="$<TARGET_FILE:airo_fake_ndi>")
add_dependencies(tst_ndireceive airo_fake_ndi)

airo_add_test(tst_multiviewcontroller)
airo_add_test(tst_multiviewmeters)
airo_add_test(tst_inputmeterfeed)
airo_add_test(tst_simulatedinputmeters)
airo_add_test(tst_audiovideosettings)
airo_add_test(tst_audiobusmixes)
airo_add_test(tst_masterlimiter)
airo_add_test(tst_newinputaudio)
airo_add_test(tst_audiobuses)
airo_add_test(tst_busoutputuse)
airo_add_test(tst_audiooutputs)
airo_add_test(tst_headphonessolo)
airo_add_test(tst_apiaudio)
airo_add_test(tst_apitransitions)
airo_add_test(tst_apppreferences)
airo_add_test(tst_themepreference)
airo_add_test(tst_apifunctions)
airo_add_test(tst_apiservers)
airo_add_test(tst_apicontroller)
airo_add_test(tst_apitokens)
airo_add_test(tst_secretencoding)
airo_add_test(tst_apipermissions)
airo_add_test(tst_apipairing)
airo_add_test(tst_obswebsocketprotocol)
airo_add_test(tst_obswebsocketserver)
airo_add_test(tst_apiobswebsocketchannel)
airo_add_test(tst_pluginregistry)
airo_add_test(tst_plugindrafts)
airo_add_test(tst_pluginwebpages)
airo_add_test(tst_webhooks)
airo_add_test(tst_webhookdelivery)
airo_add_test(tst_webhookevents)
airo_add_test(tst_webhookreliability)
airo_add_test(tst_pluginevents)
airo_add_test(tst_pluginwebhooks)
airo_add_test(tst_multicorder)
airo_add_test(tst_multicorderedges)
airo_add_test(tst_wavwriter)
airo_add_test(tst_replaycontroller)
airo_add_test(tst_trainingmode)
airo_add_test(tst_tourcontroller)
airo_add_test(tst_tourdoforme)
airo_add_test(tst_tourdialogguide)
airo_add_test(tst_tourdialoghint)
airo_add_test(tst_onboardingcontroller)
airo_add_test(tst_performancetest)
airo_add_test(tst_draftpreview)
airo_add_test(tst_draftmedia)
airo_add_test(tst_sigv4)
airo_add_test(tst_s3config)
airo_add_test(tst_s3upload)
airo_add_test(tst_uploadqueue)
airo_add_test(tst_bandwidthlimiter)
airo_add_test(tst_cloudupload)
airo_add_test(tst_updatefeed)
airo_add_test(tst_updatecontroller)
airo_add_test(tst_updateendtoend)
airo_add_test(tst_updatescripts)
airo_add_test(tst_updatepipeline)
target_compile_definitions(tst_updatepipeline PRIVATE AIRO_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
airo_add_test(tst_driveupload)
airo_add_test(tst_cloudfeed)
airo_add_test(tst_cloudsettings)
airo_add_test(tst_qrcode)
airo_add_test(tst_apisnapshots)
airo_add_test(tst_apiannouncement)
airo_add_test(tst_apiplugins)
airo_add_test(tst_assistantcatalog)
airo_add_test(tst_assistantcontroller)
airo_add_test(tst_claudeclient)
airo_add_test(tst_apiitemsteps)
airo_add_test(tst_apiidentity)

# O QR gerado pelo Airo lido pelo leitor do macOS (CIDetector, CoreImage): Objective-C++, só macOS.
if(APPLE)
    enable_language(OBJCXX)
    set(CMAKE_OBJCXX_STANDARD 20)
    set(CMAKE_OBJCXX_STANDARD_REQUIRED ON)
    qt_add_executable(tst_qrdecode tst_qrdecode.mm)
    target_link_libraries(tst_qrdecode PRIVATE airoui Qt6::Test "-framework CoreImage" "-framework Foundation")
    set_target_properties(tst_qrdecode PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    airo_set_compiler_options(tst_qrdecode)
    add_test(NAME tst_qrdecode COMMAND tst_qrdecode)
    set_tests_properties(tst_qrdecode PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;AIRO_NO_DEVICES=1")

    # Bonjour de verdade: anuncia e acha o _airo._tcp pelo próprio dns_sd (só na máquina).
    airo_add_test(tst_macbonjour)
endif()

# Tradução de teste embutida em :/test-i18n (só para tst_languagecontroller).
qt_add_lrelease(tst_languagecontroller
    TS_FILES fixtures/airo_en.ts
    QM_FILES_OUTPUT_VARIABLE airo_test_qm_files
)
set_source_files_properties(${airo_test_qm_files} PROPERTIES QT_RESOURCE_ALIAS airo_en.qm)
qt_add_resources(tst_languagecontroller "test_translations"
    PREFIX "/test-i18n"
    FILES ${airo_test_qm_files}
)

# O airo_en de verdade (o mesmo .ts do app) em :/app-i18n, para tst_translationcontexts conferir
# que o contexto gravado pelo lupdate é o que o tr() procura ao rodar.
qt_add_lrelease(tst_translationcontexts
    TS_FILES ${PROJECT_SOURCE_DIR}/i18n/airo_en.ts
    QM_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/app-i18n
    QM_FILES_OUTPUT_VARIABLE airo_app_qm_files
    OPTIONS ${AIRO_LRELEASE_OPTIONS}
)
set_source_files_properties(${airo_app_qm_files} PROPERTIES QT_RESOURCE_ALIAS airo_en.qm)
qt_add_resources(tst_translationcontexts "app_translations"
    PREFIX "/app-i18n"
    FILES ${airo_app_qm_files}
)
# A guarda contra tr() livre lê os fontes de src/ e plugins/; o caso das sugestões lê o .ts.
target_compile_definitions(tst_translationcontexts PRIVATE AIRO_SOURCE_DIR="${PROJECT_SOURCE_DIR}")

# Build com libobs: o .app precisa levar os programas auxiliares da libobs (gravar usa o
# obs-ffmpeg-mux). Falha se o empacotamento deixar algum de fora.
# Só no macOS por enquanto: os testes com a libobs de verdade são .app (MACOSX_BUNDLE) e usam
# CFFIXED_USER_HOME. No Windows e no Linux o pacote é conferido pelo teste de fumaça do CI
# (jobs windows e linux do .github/workflows/build.yml), que abre o Airo com a libobs.
if(AIRO_WITH_LIBOBS AND APPLE)
    # MultiCorder e replay com a libobs de verdade: o teste é um .app com a libobs dentro
    # (Contents/Frameworks, PlugIns e o obs-ffmpeg-mux), como o Airo. Pula se ela não iniciar.
    qt_add_executable(tst_obscaptures MACOSX_BUNDLE tst_obscaptures.cpp)
    target_link_libraries(tst_obscaptures PRIVATE airoobs Qt6::Test)
    airo_set_compiler_options(tst_obscaptures)
    airo_bundle_libobs(tst_obscaptures)
    add_test(NAME tst_obscaptures COMMAND tst_obscaptures)
    # CFFIXED_USER_HOME: as pastas "do usuário" (configuração dos módulos da libobs) ficam no build.
    set_tests_properties(tst_obscaptures PROPERTIES TIMEOUT 120 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;AIRO_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Saída NDI pelo ObsEngine com a libobs de verdade e o runtime falso do NDI (fakendi/): program
    # em UYVY, input em BGRA, troca de fonte sem refazer o sender, troca de formato no ar, áudio
    # do Master e input apagado.
    qt_add_executable(tst_obsndi MACOSX_BUNDLE tst_obsndi.cpp fakendi/FakeNdiControl.h fakendi/FakeNdiRecords.h)
    target_link_libraries(tst_obsndi PRIVATE airoobs Qt6::Test)
    target_include_directories(tst_obsndi PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    airo_set_compiler_options(tst_obsndi)
    target_compile_definitions(tst_obsndi PRIVATE AIRO_FAKE_NDI="$<TARGET_FILE:airo_fake_ndi>")
    add_dependencies(tst_obsndi airo_fake_ndi)
    airo_bundle_libobs(tst_obsndi)
    add_test(NAME tst_obsndi COMMAND tst_obsndi)
    set_tests_properties(tst_obsndi PROPERTIES TIMEOUT 120 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;AIRO_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Input NDI pelo ObsEngine com a libobs de verdade e o runtime falso do NDI: sinal pelo
    # contador, som só com "Receber o áudio da fonte", quadros devolvidos, tally e busca de fontes.
    qt_add_executable(tst_obsndiinput MACOSX_BUNDLE tst_obsndiinput.cpp fakendi/FakeNdiControl.h fakendi/FakeNdiRecords.h)
    target_link_libraries(tst_obsndiinput PRIVATE airoobs Qt6::Test)
    target_include_directories(tst_obsndiinput PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    airo_set_compiler_options(tst_obsndiinput)
    target_compile_definitions(tst_obsndiinput PRIVATE AIRO_FAKE_NDI="$<TARGET_FILE:airo_fake_ndi>")
    add_dependencies(tst_obsndiinput airo_fake_ndi)
    airo_bundle_libobs(tst_obsndiinput)
    add_test(NAME tst_obsndiinput COMMAND tst_obsndiinput)
    set_tests_properties(tst_obsndiinput PROPERTIES TIMEOUT 120 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;AIRO_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # NDI de verdade, manual (AIRO_NDI_REAL=1; sem isso pula): a saída do program achada e
    # recebida pela libndi instalada (NDI Tools) e um sender de teste entrando num input NDI.
    qt_add_executable(tst_obsndireal MACOSX_BUNDLE tst_obsndireal.cpp)
    target_link_libraries(tst_obsndireal PRIVATE airoobs Qt6::Test)
    airo_set_compiler_options(tst_obsndireal)
    airo_bundle_libobs(tst_obsndireal)
    add_test(NAME tst_obsndireal COMMAND tst_obsndireal)
    set_tests_properties(tst_obsndireal PROPERTIES TIMEOUT 120 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;AIRO_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # MultiCorder de input só de áudio (WAV) com a libobs de verdade: o vídeo com som da pasta
    # fixtures no program, gravado pela fonte de mídia.
    qt_add_executable(tst_obsaudioiso MACOSX_BUNDLE tst_obsaudioiso.cpp)
    target_link_libraries(tst_obsaudioiso PRIVATE airoobs Qt6::Test)
    airo_set_compiler_options(tst_obsaudioiso)
    target_compile_definitions(tst_obsaudioiso PRIVATE AIRO_TEST_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/fixtures")
    airo_bundle_libobs(tst_obsaudioiso)
    add_test(NAME tst_obsaudioiso COMMAND tst_obsaudioiso)
    set_tests_properties(tst_obsaudioiso PROPERTIES TIMEOUT 120 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;AIRO_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Prévia do "Adicionar input" com a libobs de verdade (mesmo empacotamento do anterior).
    qt_add_executable(tst_obsdraftpreview MACOSX_BUNDLE tst_obsdraftpreview.cpp)
    target_link_libraries(tst_obsdraftpreview PRIVATE airoobs Qt6::Test)
    airo_set_compiler_options(tst_obsdraftpreview)
    # Vídeo curto (azul, com som) para o caso de vídeo e o de isolamento do áudio.
    target_compile_definitions(tst_obsdraftpreview PRIVATE
        AIRO_TEST_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/fixtures")
    airo_bundle_libobs(tst_obsdraftpreview)
    add_test(NAME tst_obsdraftpreview COMMAND tst_obsdraftpreview)
    set_tests_properties(tst_obsdraftpreview PROPERTIES TIMEOUT 60 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;AIRO_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Enquadramento da fonte de vídeo (Ajustar, Preencher, Esticar, Tamanho original), com o vídeo curto.
    qt_add_executable(tst_obsframefit MACOSX_BUNDLE tst_obsframefit.cpp)
    target_link_libraries(tst_obsframefit PRIVATE airoobs Qt6::Test)
    airo_set_compiler_options(tst_obsframefit)
    target_compile_definitions(tst_obsframefit PRIVATE
        AIRO_TEST_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/fixtures")
    airo_bundle_libobs(tst_obsframefit)
    add_test(NAME tst_obsframefit COMMAND tst_obsframefit)
    set_tests_properties(tst_obsframefit PROPERTIES TIMEOUT 60 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;AIRO_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Mídia de um input Vídeo no ar (Repetir na mesma fonte), com o mesmo vídeo curto.
    qt_add_executable(tst_obsmedia MACOSX_BUNDLE tst_obsmedia.cpp)
    target_link_libraries(tst_obsmedia PRIVATE airoobs Qt6::Test)
    airo_set_compiler_options(tst_obsmedia)
    target_compile_definitions(tst_obsmedia PRIVATE
        AIRO_TEST_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/fixtures")
    airo_bundle_libobs(tst_obsmedia)
    add_test(NAME tst_obsmedia COMMAND tst_obsmedia)
    set_tests_properties(tst_obsmedia PROPERTIES TIMEOUT 60 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;AIRO_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Input Stream (SRT) com a libobs de verdade, só em 127.0.0.1: o program sai por uma
    # ffmpeg_output e volta por um input Stream (caller e listener, senha, queda e volta).
    qt_add_executable(tst_obsstream MACOSX_BUNDLE tst_obsstream.cpp)
    target_link_libraries(tst_obsstream PRIVATE airoobs Qt6::Test Qt6::Network)
    airo_set_compiler_options(tst_obsstream)
    airo_bundle_libobs(tst_obsstream)
    add_test(NAME tst_obsstream COMMAND tst_obsstream)
    set_tests_properties(tst_obsstream PROPERTIES TIMEOUT 240 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;AIRO_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Fontes que seguram porta ou câmera esperam a libobs soltá-las (crash ao encerrar o tour).
    qt_add_executable(tst_obssourcerelease MACOSX_BUNDLE tst_obssourcerelease.cpp)
    target_link_libraries(tst_obssourcerelease PRIVATE airoobs Qt6::Test)
    airo_set_compiler_options(tst_obssourcerelease)
    airo_bundle_libobs(tst_obssourcerelease)
    add_test(NAME tst_obssourcerelease COMMAND tst_obssourcerelease)
    set_tests_properties(tst_obssourcerelease PROPERTIES TIMEOUT 60 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;AIRO_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Buses e fones com a libobs de verdade: raw callback de cada mixagem num anel, com portas
    # de saída falsas (nunca toca som). Vídeo com som da pasta fixtures no program.
    qt_add_executable(tst_obsaudio MACOSX_BUNDLE tst_obsaudio.cpp)
    target_link_libraries(tst_obsaudio PRIVATE airoobs Qt6::Test Qt6::Network)
    airo_set_compiler_options(tst_obsaudio)
    target_compile_definitions(tst_obsaudio PRIVATE AIRO_TEST_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/fixtures")
    airo_bundle_libobs(tst_obsaudio)
    add_test(NAME tst_obsaudio COMMAND tst_obsaudio)
    set_tests_properties(tst_obsaudio PROPERTIES TIMEOUT 60 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;AIRO_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Medidores por input com a libobs de verdade: vídeo com som no program, título sem som.
    qt_add_executable(tst_obsinputmeters MACOSX_BUNDLE tst_obsinputmeters.cpp)
    target_link_libraries(tst_obsinputmeters PRIVATE airoobs Qt6::Test)
    airo_set_compiler_options(tst_obsinputmeters)
    target_compile_definitions(tst_obsinputmeters PRIVATE AIRO_TEST_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/fixtures")
    airo_bundle_libobs(tst_obsinputmeters)
    add_test(NAME tst_obsinputmeters COMMAND tst_obsinputmeters)
    set_tests_properties(tst_obsinputmeters PROPERTIES TIMEOUT 60 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;AIRO_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Teste de desempenho com a libobs de verdade: um formato curto, mede e solta tudo.
    qt_add_executable(tst_obsperformance MACOSX_BUNDLE tst_obsperformance.cpp)
    target_link_libraries(tst_obsperformance PRIVATE airoobs Qt6::Test)
    airo_set_compiler_options(tst_obsperformance)
    airo_bundle_libobs(tst_obsperformance)
    add_test(NAME tst_obsperformance COMMAND tst_obsperformance)
    set_tests_properties(tst_obsperformance PROPERTIES TIMEOUT 90 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;AIRO_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Lote Vídeo com a libobs de verdade: espaço e faixa de cor no obs_video_info e a escala na
    # GPU, com o filtro do preset, do encoder da transmissão em outra resolução.
    qt_add_executable(tst_obsvideo MACOSX_BUNDLE tst_obsvideo.cpp)
    target_link_libraries(tst_obsvideo PRIVATE airoobs Qt6::Test)
    airo_set_compiler_options(tst_obsvideo)
    airo_bundle_libobs(tst_obsvideo)
    add_test(NAME tst_obsvideo COMMAND tst_obsvideo)
    set_tests_properties(tst_obsvideo PROPERTIES TIMEOUT 60 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;AIRO_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Transmissão com a libobs de verdade para um RTMP local (ffmpeg -listen; sem ffmpeg, pula).
    qt_add_executable(tst_obsstreamer MACOSX_BUNDLE tst_obsstreamer.cpp)
    target_link_libraries(tst_obsstreamer PRIVATE airoobs Qt6::Test Qt6::Network)
    airo_set_compiler_options(tst_obsstreamer)
    airo_bundle_libobs(tst_obsstreamer)
    add_test(NAME tst_obsstreamer COMMAND tst_obsstreamer)
    set_tests_properties(tst_obsstreamer PROPERTIES TIMEOUT 90 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;AIRO_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Transições com a libobs de verdade: Wipe com direção, Merge, Stinger (vídeo com alfa feito
    # pelo ffmpeg no próprio teste; sem ffmpeg esses casos pulam) e a queda para Fade.
    qt_add_executable(tst_obstransitions MACOSX_BUNDLE tst_obstransitions.cpp)
    target_link_libraries(tst_obstransitions PRIVATE airoobs Qt6::Test)
    airo_set_compiler_options(tst_obstransitions)
    airo_bundle_libobs(tst_obstransitions)
    add_test(NAME tst_obstransitions COMMAND tst_obstransitions)
    set_tests_properties(tst_obstransitions PROPERTIES TIMEOUT 120 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;AIRO_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Snapshot JPEG da API (GET /api/v1/snapshot) pelas miniaturas da libobs de verdade.
    qt_add_executable(tst_obssnapshot MACOSX_BUNDLE tst_obssnapshot.cpp)
    target_link_libraries(tst_obssnapshot PRIVATE airoobs Qt6::Test)
    airo_set_compiler_options(tst_obssnapshot)
    airo_bundle_libobs(tst_obssnapshot)
    add_test(NAME tst_obssnapshot COMMAND tst_obssnapshot)
    set_tests_properties(tst_obssnapshot PROPERTIES TIMEOUT 60 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;AIRO_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Lower third do input Título: só a faixa embaixo, resto transparente; como overlay, a
    # câmera aparece acima da faixa (tela cheia continua cobrindo), pelas miniaturas do ObsEngine.
    qt_add_executable(tst_obslowerthird MACOSX_BUNDLE tst_obslowerthird.cpp)
    target_link_libraries(tst_obslowerthird PRIVATE airoobs Qt6::Test)
    airo_set_compiler_options(tst_obslowerthird)
    airo_bundle_libobs(tst_obslowerthird)
    add_test(NAME tst_obslowerthird COMMAND tst_obslowerthird)
    set_tests_properties(tst_obslowerthird PROPERTIES TIMEOUT 60 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;AIRO_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Quadro cru do conta-gotas (sem os filtros da aba Imagem), pelo ObsEngine.
    qt_add_executable(tst_obsinputframe MACOSX_BUNDLE tst_obsinputframe.cpp)
    target_link_libraries(tst_obsinputframe PRIVATE airoobs Qt6::Test)
    airo_set_compiler_options(tst_obsinputframe)
    airo_bundle_libobs(tst_obsinputframe)
    add_test(NAME tst_obsinputframe COMMAND tst_obsinputframe)
    set_tests_properties(tst_obsinputframe PROPERTIES TIMEOUT 60 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;AIRO_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    # Input Navegador e páginas de plugin com o obs-browser + CEF do OBS.app, pelo ObsEngine:
    # pixels de uma página local, overlay transparente, recarregar, WebPage de plugin (servidor
    # em 127.0.0.1), o panel.html do Meu Hinário pelo PanelServer e fechar o motor com páginas
    # abertas sem travar.
    if(AIRO_WITH_BROWSER)
        qt_add_executable(tst_obsbrowser MACOSX_BUNDLE tst_obsbrowser.cpp)
        target_link_libraries(tst_obsbrowser PRIVATE airoobs meuhinario_plugin Qt6::Test Qt6::Network)
        airo_set_compiler_options(tst_obsbrowser)
        airo_bundle_libobs(tst_obsbrowser)
        airo_bundle_obs_browser(tst_obsbrowser)
        add_test(NAME tst_obsbrowser COMMAND tst_obsbrowser)
        set_tests_properties(tst_obsbrowser PROPERTIES TIMEOUT 120 ENVIRONMENT
            "QT_QPA_PLATFORM=offscreen;AIRO_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

        # "Áudio da página": tom do WebAudio de uma página local até o medidor da fonte e a
        # mixagem do Master (porta de teste, nunca toca); desligado e fora do ar, silêncio.
        qt_add_executable(tst_obsbrowseraudio MACOSX_BUNDLE tst_obsbrowseraudio.cpp)
        target_link_libraries(tst_obsbrowseraudio PRIVATE airoobs Qt6::Test)
        airo_set_compiler_options(tst_obsbrowseraudio)
        airo_bundle_libobs(tst_obsbrowseraudio)
        airo_bundle_obs_browser(tst_obsbrowseraudio)
        add_test(NAME tst_obsbrowseraudio COMMAND tst_obsbrowseraudio)
        set_tests_properties(tst_obsbrowseraudio PROPERTIES TIMEOUT 120 ENVIRONMENT
            "QT_QPA_PLATFORM=offscreen;AIRO_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

        # Medida manual do custo das páginas (CPU e memória com N páginas animadas), fora do
        # ctest e do build padrão: cmake --build <build> --target bench_obsbrowserload.
        qt_add_executable(bench_obsbrowserload MACOSX_BUNDLE bench_obsbrowserload.cpp)
        set_target_properties(bench_obsbrowserload PROPERTIES EXCLUDE_FROM_ALL TRUE)
        target_link_libraries(bench_obsbrowserload PRIVATE airoobs Qt6::Gui)
        airo_set_compiler_options(bench_obsbrowserload)
        airo_bundle_libobs(bench_obsbrowserload)
        airo_bundle_obs_browser(bench_obsbrowserload)
    endif()

    foreach(helper IN LISTS AIRO_OBS_HELPERS)
        add_test(NAME bundle_has_${helper}
                 COMMAND test -x "$<TARGET_BUNDLE_CONTENT_DIR:airo>/MacOS/${helper}")
    endforeach()
endif()
add_subdirectory(plugins)

# Plugins instalados (App.externalPlugins e App.pluginStore) com o plugin de exemplo de verdade:
# o executável, o plugin.json e o pacote que o build monta (exemplo-externo-pacote).
foreach(test tst_externalplugins tst_pluginstore)
    airo_add_test(${test})
    target_sources(${test} PRIVATE InstalledPluginsFixture.h)
    target_compile_definitions(${test} PRIVATE
        AIRO_EXEMPLO_EXE="$<TARGET_FILE:airo-plugin-exemplo>"
        AIRO_EXEMPLO_MANIFEST="${PROJECT_SOURCE_DIR}/plugins/exemplo-externo/plugin.json"
        AIRO_EXEMPLO_PACKAGE="${CMAKE_BINARY_DIR}/plugins/exemplo-externo/exemplo-externo.airoplugin")
    add_dependencies(${test} airo-plugin-exemplo exemplo-externo-pacote)
endforeach()
