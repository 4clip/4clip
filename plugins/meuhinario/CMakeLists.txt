# Plugin Meu Hinário (vem com o Take). Ver docs/plugins/MEU-HINARIO.md.
#   domain/   lógica pura: telas, apresentação, desenho da letra (testes próprios)
#   library/  API do Meu Hinário, login por código, cache em disco, sincronização
#   app/      o TakePlugin e os objetos que o QML usa
#   qml/      formulário, aba, janela Hinário e página de configurações (módulo TakeMeuHinario)
# Só depende do contrato de plugins (take_plugin_api), nunca do resto do Take.
add_subdirectory(domain)
add_subdirectory(library)

qt_add_library(meuhinario_plugin STATIC)

qt_add_qml_module(meuhinario_plugin
    URI TakeMeuHinario
    VERSION 1.0
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/TakeMeuHinario
    DEPENDENCIES TakeUi
    QML_FILES
        qml/HymnalForm.qml
        qml/HymnalTab.qml
        qml/HymnalWindow.qml
        qml/LoginCard.qml
        qml/MeuHinarioSettings.qml
        qml/SettingChoice.qml
    SOURCES
        app/AccountService.cpp
        app/AccountService.h
        app/Actions.h
        app/FrameWriter.cpp
        app/FrameWriter.h
        app/HymnBrowser.cpp
        app/HymnBrowser.h
        app/HymnCommands.cpp
        app/HymnCommands.h
        app/HymnalFilter.cpp
        app/HymnalFilter.h
        app/HymnalState.cpp
        app/HymnalState.h
        app/HymnEvents.cpp
        app/HymnEvents.h
        app/HymnSource.cpp
        app/HymnSource.h
        app/HymnTitleSearch.cpp
        app/HymnTitleSearch.h
        app/InputBinding.cpp
        app/InputBinding.h
        app/KnownHymns.cpp
        app/KnownHymns.h
        app/MeuHinarioPlugin.cpp
        app/MeuHinarioPlugin.h
        app/PresentationHub.cpp
        app/PresentationHub.h
)

target_include_directories(meuhinario_plugin PUBLIC app)
target_link_libraries(meuhinario_plugin PUBLIC take_plugin_api meuhinario_domain meuhinario_library Qt6::Quick)
take_set_compiler_options(meuhinario_plugin)

if(TAKE_BUILD_TESTS)
    add_subdirectory(tests)
endif()
