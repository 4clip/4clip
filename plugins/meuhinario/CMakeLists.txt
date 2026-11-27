# Plugin Meu Hinário (vem com o 4clip). Ver docs/plugins/MEU-HINARIO.md.
#   domain/   lógica pura: telas, apresentação, desenho da letra (testes próprios)
#   library/  API do Meu Hinário, login por código, cache em disco, sincronização
#   app/      o FourclipPlugin e os objetos que o QML usa
#   qml/      formulário, aba, janela Hinário e página de configurações (módulo FourclipMeuHinario)
# O desenho da letra, o transporte HTTP, o servidor local e o panel.html vêm da biblioteca comum
# dos plugins (plugins/common: fourclipplugin_render e fourclipplugin_common).
# Só depende do contrato de plugins (fourclip_plugin_api) e de plugins/common, nunca do resto do 4clip.
add_subdirectory(domain)
add_subdirectory(library)

qt_add_library(meuhinario_plugin STATIC)

qt_add_qml_module(meuhinario_plugin
    URI FourclipMeuHinario
    VERSION 1.0
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/FourclipMeuHinario
    DEPENDENCIES FourclipUi
    QML_FILES
        qml/HymnalDraftControls.qml
        qml/HymnalForm.qml
        qml/HymnalSidebar.qml
        qml/HymnalTab.qml
        qml/HymnalWindow.qml
        qml/LoginCard.qml
        qml/MeuHinarioSettings.qml
        qml/SettingChoice.qml
        qml/StanzaStepper.qml
        qml/HymnalQueue.qml
        qml/HymnalLiveBar.qml
    SOURCES
        app/AccountService.cpp
        app/AccountService.h
        app/Actions.h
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
        app/OutputAliases.h
        app/PresentationHub.cpp
        app/PresentationHub.h
        app/SyncSchedule.cpp
        app/SyncSchedule.h
        app/WindowPlacement.cpp
        app/WindowPlacement.h
)

target_include_directories(meuhinario_plugin PUBLIC app)
find_package(Qt6 REQUIRED COMPONENTS Network WebSockets)
target_link_libraries(meuhinario_plugin PUBLIC fourclip_plugin_api fourclipplugin_common meuhinario_domain meuhinario_library
                                               Qt6::Quick Qt6::Network Qt6::WebSockets)
fourclip_set_compiler_options(meuhinario_plugin)

if(FOURCLIP_BUILD_TESTS)
    add_subdirectory(tests)
endif()
