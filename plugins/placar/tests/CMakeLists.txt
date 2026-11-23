find_package(Qt6 6.8 REQUIRED COMPONENTS Test Network WebSockets)

# Testes do app/ do Placar (o TakePlugin, o jogo do preset e a saída), com o FakeHost comum
# (takeplugin_testsupport) e HubFixture.h (relógio passado à mão). Sem rede além de 127.0.0.1.
function(placar_add_test name)
    qt_add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE placar_plugin takeplugin_testsupport Qt6::Test ${ARGN})
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    set_target_properties(${name} PROPERTIES AUTOMOC ON MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    if(COMMAND take_set_compiler_options)
        take_set_compiler_options(${name})
    endif()
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()

# Registro: tipo, ações (remote), evento, aba e janela Placar, sem configurações, QML no módulo.
placar_add_test(tst_sb_plugin)
# Jogo do preset: criado pelo formulário, repetido em todos os inputs, maior revisão vence; e o
# `controller` do QML (aba e janela).
placar_add_test(tst_sb_hub)
# Cada ação (atalhos, cartão, API) e os parâmetros da API.
placar_add_test(tst_sb_commands)
# PNG a cada mudança e a cada segundo sem página; com página, uma por input e PNG só nas mudanças.
placar_add_test(tst_sb_output)
# scoreboard.html em /sb/<token> no PanelServer comum: 127.0.0.1, 404, estado ao conectar.
placar_add_test(tst_sb_pageserver Qt6::Network Qt6::WebSockets)
# scoreboard.changed só em pontos, período, times, zerar e desfazer.
placar_add_test(tst_sb_events)
# Prévia do "Adicionar input" sem criar jogo nem mexer no jogo existente.
placar_add_test(tst_sb_draft)
# Retomada: recovery.json a cada mudança, o mais novo oferecido ao abrir, relógio sempre parado.
placar_add_test(tst_sb_recovery)
# O modelo "Evento esportivo" do core cita o plugin e o tipo do Placar em texto: confere as cópias
# (só o teste liga o core; o código do core continua sem depender do plugin).
placar_add_test(tst_sb_template takeui)
