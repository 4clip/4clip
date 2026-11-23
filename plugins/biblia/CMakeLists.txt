# Plugin Bíblia (vem com o Take). Ver o desenho em docs/plugins (BIBLIA.md, quando a interface
# entrar).
#   domain/   lógica pura: pacote, passagens, referências, telas, leitura e busca (testes próprios)
#   library/  lista de versões e pacote do Meu Hinário (sem conta), disco, carga e downloads
#   tests/data/bible-mini.json  pacote sintético dos testes (texto de mentira)
# O app/ (o TakePlugin) e o qml/ entram nas próximas etapas; por enquanto só os dois alvos
# compilam e são testados, sem aparecer no Take.
# Só depende do contrato de plugins (take_plugin_api) e de plugins/common, nunca do resto do Take.

# Teste do plugin: executável QtTest com o pacote sintético em :/bibletest/bible-mini.json e o
# cabeçalho BibleSamples.h (plugins/biblia/tests).
# Quem chama faz find_package(Qt6 COMPONENTS Test) antes.
function(biblia_add_test name)
    set(biblia_tests_dir "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/tests")
    qt_add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE ${ARGN} Qt6::Test)
    target_include_directories(${name} PRIVATE ${biblia_tests_dir})
    qt_add_resources(${name} "${name}_data"
        PREFIX /bibletest
        BASE "${biblia_tests_dir}/data"
        FILES "${biblia_tests_dir}/data/bible-mini.json"
    )
    set_target_properties(${name} PROPERTIES AUTOMOC ON MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
    if(COMMAND take_set_compiler_options)
        take_set_compiler_options(${name})
    endif()
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()

add_subdirectory(domain)
add_subdirectory(library)
