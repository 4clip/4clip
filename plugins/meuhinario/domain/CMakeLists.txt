# Domínio do plugin Meu Hinário: lógica pura (telas, apresentação, desenho da letra).
# Só QtCore/QtGui; nada aqui depende do Take.
find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui)

add_library(meuhinario_domain STATIC
    MeuHinarioTypes.h
    Slides.h Slides.cpp
    HymnQueue.h HymnQueue.cpp
    Presentation.h Presentation.cpp
    HymnFrame.h HymnFrame.cpp
    RenderOptions.h
    TextBoxStyle.h TextBoxStyle.cpp
    WrappedText.h WrappedText.cpp
    BackgroundPainter.h BackgroundPainter.cpp
    TextBoxPainter.h TextBoxPainter.cpp
    SlideRenderer.h SlideRenderer.cpp
    PanelMessage.h PanelMessage.cpp
    StanzaPosition.h StanzaPosition.cpp
)
target_include_directories(meuhinario_domain PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(meuhinario_domain PUBLIC Qt6::Core Qt6::Gui)
target_compile_features(meuhinario_domain PUBLIC cxx_std_20)
if(COMMAND take_set_compiler_options)
    take_set_compiler_options(meuhinario_domain)
endif()

if(TAKE_BUILD_TESTS OR MEUHINARIO_STANDALONE)
    add_subdirectory(tests)
endif()
