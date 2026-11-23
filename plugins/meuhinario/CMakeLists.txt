# Plugin Meu Hinário (vem com o Take). Ver docs/plugins/MEU-HINARIO.md.
#   domain/   lógica pura: telas, apresentação, desenho da letra (testes próprios)
#   library/  API do Meu Hinário, login por código, cache em disco, sincronização
#   app/      o TakePlugin e os objetos que o QML usa
#   qml/      formulário, aba, janela Hinário e página de configurações (módulo TakeMeuHinario)
#   resources/ panel.html do Meu Hinário (desenho da letra numa fonte web local)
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
        qml/HymnalDraftControls.qml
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
        app/HymnDraftPreview.cpp
        app/HymnDraftPreview.h
        app/HymnDraftStanzas.cpp
        app/HymnDraftStanzas.h
        app/HymnalFilter.cpp
        app/HymnalFilter.h
        app/HymnalState.cpp
        app/HymnalState.h
        app/HymnEvents.cpp
        app/HymnEvents.h
        app/HymnRundownCues.cpp
        app/HymnRundownCues.h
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
        app/PanelServer.cpp
        app/PanelServer.h
        app/PresentationHub.cpp
        app/PresentationHub.h
        app/SlideOutput.cpp
        app/SlideOutput.h
        app/SyncSchedule.cpp
        app/SyncSchedule.h
        app/WindowPlacement.cpp
        app/WindowPlacement.h
)

# panel.html do Meu Hinário (cópia versionada, MIT; ver docs/plugins/MEU-HINARIO.md), servido
# pelo PanelServer às fontes web dos inputs Hinário.
qt_add_resources(meuhinario_plugin meuhinario_panel
    PREFIX /meuhinario
    BASE resources
    FILES resources/panel.html
)

target_include_directories(meuhinario_plugin PUBLIC app)
find_package(Qt6 REQUIRED COMPONENTS Network WebSockets)
target_link_libraries(meuhinario_plugin PUBLIC take_plugin_api meuhinario_domain meuhinario_library Qt6::Quick
                                               Qt6::Network Qt6::WebSockets)
take_set_compiler_options(meuhinario_plugin)

if(TAKE_BUILD_TESTS)
    add_subdirectory(tests)
endif()
