# Testes da área external dos plugins instaláveis (processo separado, canal, SDK e exemplo).
# Linkam só em take_plugin_external (+ Qt6::Test); os que iniciam o processo usam o executável
# do plugin de exemplo.
function(take_add_external_test name)
    qt_add_executable(${name} ${name}.cpp ExtFakeHost.h)
    target_link_libraries(${name} PRIVATE take_plugin_external Qt6::Test)
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_compile_definitions(${name} PRIVATE TAKE_EXEMPLO_EXE="$<TARGET_FILE:take-plugin-exemplo>")
    add_dependencies(${name} take-plugin-exemplo)
    set_target_properties(${name} PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    take_set_compiler_options(${name})
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()

take_add_external_test(tst_ext_restartpolicy)
take_add_external_test(tst_ext_pluginlog)
take_add_external_test(tst_ext_channel)
take_add_external_test(tst_ext_hostbridge)
take_add_external_test(tst_ext_packageqml)
take_add_external_test(tst_ext_packageqmlguard)
target_link_libraries(tst_ext_packageqmlguard PRIVATE Qt6::Gui Qt6::Quick)
take_add_external_test(tst_ext_externalplugin)
