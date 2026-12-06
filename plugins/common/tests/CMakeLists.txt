find_package(Qt6 6.8 REQUIRED COMPONENTS Test Network)

function(plugincommon_add_test name)
    qt_add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE ${ARGN} Qt6::Test)
    set_target_properties(${name} PROPERTIES AUTOMOC ON MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    if(COMMAND fourclip_set_compiler_options)
        fourclip_set_compiler_options(${name})
    endif()
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()

# Desenho da tela em QPainter e mensagem `state` do panel.html (movidos do Meu Hinário).
plugincommon_add_test(tst_pc_renderer fourclipplugin_render)
plugincommon_add_test(tst_pc_panelmessage fourclipplugin_render)
# Fundo transparente sem chave: o preto da imagem vira alfa.
plugincommon_add_test(tst_pc_blackasalpha fourclipplugin_render)
# NetworkTransport contra um servidor HTTP de teste em 127.0.0.1: cabeçalhos, User-Agent e URL.
plugincommon_add_test(tst_pc_transport fourclipplugin_common Qt6::Network)
# Em qual input uma ação de plugin age (Placar, Bíblia).
plugincommon_add_test(tst_pc_targetinput fourclipplugin_common)
# Tela do Hinário e da Bíblia desenhada fora da thread do Qt e entregue em memória (sem PNG).
plugincommon_add_test(tst_pc_slideoutput fourclipplugin_common fourclipplugin_testsupport)
