# Testes da área external dos plugins instaláveis (processo separado, canal, SDK e exemplo).
# Linkam só em fourclip_plugin_external (+ Qt6::Test); os que iniciam o processo usam o executável
# do plugin de exemplo.
function(fourclip_add_external_test name)
    qt_add_executable(${name} ${name}.cpp ExtFakeHost.h)
    target_link_libraries(${name} PRIVATE fourclip_plugin_external Qt6::Test)
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_compile_definitions(${name} PRIVATE FOURCLIP_EXEMPLO_EXE="$<TARGET_FILE:fourclip-plugin-exemplo>")
    add_dependencies(${name} fourclip-plugin-exemplo)
    set_target_properties(${name} PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    fourclip_set_compiler_options(${name})
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()

fourclip_add_external_test(tst_ext_restartpolicy)
fourclip_add_external_test(tst_ext_pluginlog)
fourclip_add_external_test(tst_ext_channel)
fourclip_add_external_test(tst_ext_hostbridge)
fourclip_add_external_test(tst_ext_packageqml)
fourclip_add_external_test(tst_ext_packageqmlguard)
target_link_libraries(tst_ext_packageqmlguard PRIVATE Qt6::Gui Qt6::Quick)
fourclip_add_external_test(tst_ext_externalplugin)
