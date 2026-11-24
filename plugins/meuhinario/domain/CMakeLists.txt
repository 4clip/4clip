# Domínio do plugin Meu Hinário: lógica pura (telas, apresentação). O desenho da letra vem de
# plugins/common (airoplugin_render). Só QtCore/QtGui; nada aqui depende do Airo.
find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui)

add_library(meuhinario_domain STATIC
    MeuHinarioTypes.h
    Slides.h Slides.cpp
    HymnQueue.h HymnQueue.cpp
    Presentation.h Presentation.cpp
    HymnFrame.h HymnFrame.cpp
    PanelAliases.h
    StanzaPosition.h StanzaPosition.cpp
)
target_include_directories(meuhinario_domain PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(meuhinario_domain PUBLIC airoplugin_render Qt6::Core Qt6::Gui)
target_compile_features(meuhinario_domain PUBLIC cxx_std_20)
if(COMMAND airo_set_compiler_options)
    airo_set_compiler_options(meuhinario_domain)
endif()

if(AIRO_BUILD_TESTS OR MEUHINARIO_STANDALONE)
    add_subdirectory(tests)
endif()
