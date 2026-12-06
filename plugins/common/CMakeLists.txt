# Biblioteca comum dos plugins que vêm com o 4clip (Meu Hinário, Bíblia). Ver
# docs/plugins/SISTEMA-DE-PLUGINS.md. Namespace fourclip::plugincommon.
#   render/    estilo do painel, tela, desenho em QPainter e mensagem do panel.html (só Core/Gui)
#   text/      normalização de texto para busca local
#   net/       transporte HTTP (ApiTransport, NetworkTransport)
#   storage/   arquivo JSON gravado de forma atômica
#   output/    saída da tela do input: quadro (em memória ou PNG), servidor local e panel.html
#   input/     regras comuns sobre os inputs do plugin (em qual input uma ação age)
#   resources/ panel.html do Meu Hinário (cópia versionada, MIT; ver docs/plugins/MEU-HINARIO.md)
# Só depende do contrato de plugins (fourclip_plugin_api), nunca do resto do 4clip.
find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Network WebSockets)

# Desenho e texto: só QtCore/QtGui, para o domínio dos plugins continuar sem rede.
add_library(fourclipplugin_render STATIC
    render/PanelStyle.h
    render/Slide.h
    render/RenderOptions.h
    render/TextBoxStyle.h render/TextBoxStyle.cpp
    render/WrappedText.h render/WrappedText.cpp
    render/BackgroundPainter.h render/BackgroundPainter.cpp
    render/BlackAsAlpha.h render/BlackAsAlpha.cpp
    render/TextBoxPainter.h render/TextBoxPainter.cpp
    render/SlideRenderer.h render/SlideRenderer.cpp
    render/PanelMessage.h render/PanelMessage.cpp
    text/SearchText.h text/SearchText.cpp
)
target_include_directories(fourclipplugin_render PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/render
    ${CMAKE_CURRENT_SOURCE_DIR}/text
)
target_link_libraries(fourclipplugin_render PUBLIC Qt6::Core Qt6::Gui)
target_compile_features(fourclipplugin_render PUBLIC cxx_std_20)
if(COMMAND fourclip_set_compiler_options)
    fourclip_set_compiler_options(fourclipplugin_render)
endif()

# Rede, cache em disco e saída da tela (servidor local com WebSocket).
add_library(fourclipplugin_common STATIC
    PluginCommonLogging.h PluginCommonLogging.cpp
    net/ApiTransport.h net/ApiTransport.cpp
    net/NetworkTransport.h net/NetworkTransport.cpp
    net/MeuHinarioServer.h
    storage/JsonFile.h storage/JsonFile.cpp
    input/TargetInput.h input/TargetInput.cpp
    output/FrameFiles.h output/FrameFiles.cpp
    output/FrameLook.h output/FrameLook.cpp
    output/FrameRenderQueue.h output/FrameRenderQueue.cpp
    output/FrameWriter.h output/FrameWriter.cpp
    output/PanelServer.h output/PanelServer.cpp
    output/SlideOutput.h output/SlideOutput.cpp
)
set_target_properties(fourclipplugin_common PROPERTIES AUTOMOC ON)
target_include_directories(fourclipplugin_common PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/net
    ${CMAKE_CURRENT_SOURCE_DIR}/storage
    ${CMAKE_CURRENT_SOURCE_DIR}/output
    ${CMAKE_CURRENT_SOURCE_DIR}/input
)
target_link_libraries(fourclipplugin_common PUBLIC fourclipplugin_render fourclip_plugin_api Qt6::Network Qt6::WebSockets)
target_compile_features(fourclipplugin_common PUBLIC cxx_std_20)
if(COMMAND fourclip_set_compiler_options)
    fourclip_set_compiler_options(fourclipplugin_common)
endif()

# panel.html servido pelo PanelServer às fontes web dos inputs (:/plugincommon/panel.html).
qt_add_resources(fourclipplugin_common plugincommon_panel
    PREFIX /plugincommon
    BASE resources
    FILES resources/panel.html
)

# FakeTransport e FakeHost para os testes dos plugins (só cabeçalhos).
add_library(fourclipplugin_testsupport INTERFACE)
target_include_directories(fourclipplugin_testsupport INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
target_link_libraries(fourclipplugin_testsupport INTERFACE fourclip_plugin_api)

if(FOURCLIP_BUILD_TESTS)
    add_subdirectory(tests)
endif()
