find_package(Qt6 REQUIRED COMPONENTS Test)

# Cada teste é um executável QtTest que linka direto na biblioteca takeui.
function(take_add_test name)
    qt_add_executable(${name} ${name}.cpp FakeEngine.h)
    target_link_libraries(${name} PRIVATE takeui Qt6::Test)
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    set_target_properties(${name} PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    take_set_compiler_options(${name})
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()

take_add_test(tst_switchercontroller)
take_add_test(tst_shortcutcontroller)
take_add_test(tst_overlaycontroller)
take_add_test(tst_inputmodels)
take_add_test(tst_outputcontroller)
take_add_test(tst_inputscontroller)
take_add_test(tst_languagecontroller)
take_add_test(tst_sequencecursor)
take_add_test(tst_slidedeck)
take_add_test(tst_propertytabs)
take_add_test(tst_layerrules)
take_add_test(tst_triggercontroller)
take_add_test(tst_placement)
take_add_test(tst_projectserializer)
take_add_test(tst_presetscontroller)
take_add_test(tst_mediarelocation)
take_add_test(tst_mediapack)
take_add_test(tst_missingmediacontroller)
take_add_test(tst_streamingcontroller)
take_add_test(tst_videosurface)
take_add_test(tst_recordingcontroller)
take_add_test(tst_groupscontroller)
take_add_test(tst_inputselection)
take_add_test(tst_loudnessmeter)
take_add_test(tst_programloudness)
take_add_test(tst_mediacontroller)
take_add_test(tst_outputhealth)
take_add_test(tst_rundowncontroller)
take_add_test(tst_workspacecontroller)
take_add_test(tst_outputrouting)
take_add_test(tst_externaloutputcontroller)
take_add_test(tst_multiviewcontroller)
take_add_test(tst_audiovideosettings)
take_add_test(tst_apppreferences)
take_add_test(tst_apifunctions)
take_add_test(tst_apiservers)
take_add_test(tst_apicontroller)
take_add_test(tst_apitokens)
take_add_test(tst_apipermissions)
take_add_test(tst_apipairing)
take_add_test(tst_pluginregistry)
take_add_test(tst_webhooks)
take_add_test(tst_webhookdelivery)
take_add_test(tst_webhookevents)
take_add_test(tst_webhookreliability)
take_add_test(tst_pluginevents)
take_add_test(tst_pluginwebhooks)
take_add_test(tst_multicorder)
take_add_test(tst_multicorderedges)
take_add_test(tst_replaycontroller)
take_add_test(tst_sigv4)
take_add_test(tst_s3config)
take_add_test(tst_s3upload)
take_add_test(tst_uploadqueue)
take_add_test(tst_bandwidthlimiter)
take_add_test(tst_cloudupload)
take_add_test(tst_driveupload)
take_add_test(tst_cloudfeed)
take_add_test(tst_cloudsettings)

# Tradução de teste embutida em :/test-i18n (só para tst_languagecontroller).
qt_add_lrelease(tst_languagecontroller
    TS_FILES fixtures/take_en.ts
    QM_FILES_OUTPUT_VARIABLE take_test_qm_files
)
set_source_files_properties(${take_test_qm_files} PROPERTIES QT_RESOURCE_ALIAS take_en.qm)
qt_add_resources(tst_languagecontroller "test_translations"
    PREFIX "/test-i18n"
    FILES ${take_test_qm_files}
)

# Build com libobs: o .app precisa levar os programas auxiliares da libobs (gravar usa o
# obs-ffmpeg-mux). Falha se o empacotamento deixar algum de fora.
if(TAKE_WITH_LIBOBS)
    # MultiCorder e replay com a libobs de verdade: o teste é um .app com a libobs dentro
    # (Contents/Frameworks, PlugIns e o obs-ffmpeg-mux), como o Take. Pula se ela não iniciar.
    qt_add_executable(tst_obscaptures MACOSX_BUNDLE tst_obscaptures.cpp)
    target_link_libraries(tst_obscaptures PRIVATE takeobs Qt6::Test)
    take_set_compiler_options(tst_obscaptures)
    take_bundle_libobs(tst_obscaptures)
    add_test(NAME tst_obscaptures COMMAND tst_obscaptures)
    # CFFIXED_USER_HOME: as pastas "do usuário" (configuração dos módulos da libobs) ficam no build.
    set_tests_properties(tst_obscaptures PROPERTIES TIMEOUT 120 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;TAKE_NO_DEVICES=1;CFFIXED_USER_HOME=${CMAKE_CURRENT_BINARY_DIR}/obs-home")

    foreach(helper IN LISTS TAKE_OBS_HELPERS)
        add_test(NAME bundle_has_${helper}
                 COMMAND test -x "$<TARGET_BUNDLE_CONTENT_DIR:take>/MacOS/${helper}")
    endforeach()
endif()
