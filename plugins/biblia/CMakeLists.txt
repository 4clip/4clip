# Plugin Bíblia (vem com o Take). Ver o desenho em docs/plugins (BIBLIA.md, quando a interface
# entrar).
#   domain/   lógica pura: pacote, passagens, referências, telas, leitura e busca (testes próprios)
#   library/  lista de versões e pacote do Meu Hinário (sem conta), disco, carga e downloads
#   app/      o TakePlugin (BibliaPlugin) e os objetos que o QML usa (módulo TakeBiblia)
#   tests/    testes do app/ com o FakeHost comum; data/bible-mini.json é o pacote sintético
# O qml/ entra na próxima etapa, junto com o registro em src/main.cpp: por enquanto o plugin
# compila e é testado, sem aparecer no Take.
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

qt_add_library(biblia_plugin STATIC)

# Só SOURCES por enquanto; os QML_FILES (formulário, aba, janela, configurações) vêm com a
# interface. formQml/tabQml/página/janela do BibliaPlugin já apontam para eles.
qt_add_qml_module(biblia_plugin
    URI TakeBiblia
    VERSION 1.0
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/TakeBiblia
    DEPENDENCIES TakeUi
    SOURCES
        app/Actions.h
        app/BibleBinding.cpp
        app/BibleBinding.h
        app/BibleCommands.cpp
        app/BibleCommands.h
        app/BibleController.cpp
        app/BibleController.h
        app/BibleDraftPreview.cpp
        app/BibleDraftPreview.h
        app/BibleEvents.cpp
        app/BibleEvents.h
        app/BiblePicker.cpp
        app/BiblePicker.h
        app/BibleState.cpp
        app/BibleState.h
        app/BibliaPlugin.cpp
        app/BibliaPlugin.h
        app/ErrorTexts.cpp
        app/ErrorTexts.h
        app/PanelLook.cpp
        app/PanelLook.h
        app/PassageText.cpp
        app/PassageText.h
        app/ReadingBindings.cpp
        app/ReadingBindings.h
        app/ReadingHub.cpp
        app/ReadingHub.h
        app/ReadingMaps.cpp
        app/ReadingMaps.h
        app/ReadingOutput.cpp
        app/ReadingOutput.h
        app/ReadingView.cpp
        app/ReadingView.h
        app/VerseFinder.cpp
        app/VerseFinder.h
        app/VersionsPanel.cpp
        app/VersionsPanel.h
        app/models/BookListModel.cpp
        app/models/BookListModel.h
        app/models/PassageQueueModel.cpp
        app/models/PassageQueueModel.h
        app/models/VerseListModel.cpp
        app/models/VerseListModel.h
        app/models/VerseSearchModel.cpp
        app/models/VerseSearchModel.h
        app/models/VersionListModel.cpp
        app/models/VersionListModel.h
)

target_include_directories(biblia_plugin PUBLIC app app/models)
target_link_libraries(biblia_plugin PUBLIC take_plugin_api biblia_library takeplugin_common Qt6::Quick)
take_set_compiler_options(biblia_plugin)

if(TAKE_BUILD_TESTS)
    add_subdirectory(tests)
endif()
