# Testes da área external dos plugins instaláveis (processo separado, canal, SDK e exemplo).
# Linkam só em airo_plugin_external (+ Qt6::Test); os que iniciam o processo usam o executável
# do plugin de exemplo.
function(airo_add_external_test name)
    qt_add_executable(${name} ${name}.cpp ExtFakeHost.h)
    target_link_libraries(${name} PRIVATE airo_plugin_external Qt6::Test)
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_compile_definitions(${name} PRIVATE AIRO_EXEMPLO_EXE="$<TARGET_FILE:airo-plugin-exemplo>")
    add_dependencies(${name} airo-plugin-exemplo)
    set_target_properties(${name} PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    airo_set_compiler_options(${name})
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()

airo_add_external_test(tst_ext_restartpolicy)
airo_add_external_test(tst_ext_pluginlog)
airo_add_external_test(tst_ext_channel)
airo_add_external_test(tst_ext_hostbridge)
airo_add_external_test(tst_ext_packageqml)
airo_add_external_test(tst_ext_packageqmlguard)
target_link_libraries(tst_ext_packageqmlguard PRIVATE Qt6::Gui Qt6::Quick)
airo_add_external_test(tst_ext_externalplugin)
