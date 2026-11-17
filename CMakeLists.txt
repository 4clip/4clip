cmake_minimum_required(VERSION 3.21)

project(Take
    VERSION 0.1.0
    DESCRIPTION "Switcher de vídeo ao vivo para igrejas"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(TAKE_BUILD_TESTS "Compilar os testes automatizados" ON)
option(TAKE_WARNINGS_AS_ERRORS "Tratar avisos do compilador como erro (use no CI)" OFF)
option(TAKE_WITH_LIBOBS "Usar a libobs como motor de vídeo (etapa 2; ainda não implementado)" OFF)

if(TAKE_WITH_LIBOBS)
    message(FATAL_ERROR "TAKE_WITH_LIBOBS ainda não está implementado. Veja docs/ARCHITECTURE.md (etapa 2).")
endif()

find_package(Qt6 6.8 REQUIRED COMPONENTS Quick QuickControls2 LinguistTools)
qt_standard_project_setup(REQUIRES 6.8 I18N_SOURCE_LANGUAGE pt_BR)

include(cmake/TakeCompilerOptions.cmake)

# ---------------------------------------------------------------------------
# takeui: biblioteca estática com todo o C++ (domínio, motor, modelos,
# controladores) e a interface QML. O app e os testes linkam nela.
# ---------------------------------------------------------------------------
qt_add_library(takeui STATIC)

set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(takeui
    URI TakeUi
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/Theme.qml
        qml/TButton.qml
        qml/TFader.qml
        qml/TopBar.qml
        qml/VideoView.qml
        qml/ProgramComposite.qml
        qml/MonitorPanel.qml
        qml/TransitionPanel.qml
        qml/AudioMixer.qml
        qml/ChannelStrip.qml
        qml/InputsPanel.qml
        qml/GroupTabs.qml
        qml/InputCard.qml
        qml/FooterBar.qml
        qml/ProgramOutputWindow.qml
    SOURCES
        src/core/DemoProject.cpp
        src/core/DemoProject.h
        src/core/Input.h
        src/core/InputKind.cpp
        src/core/InputKind.h
        src/core/Logging.cpp
        src/core/Logging.h
        src/core/Project.h
        src/engine/Engine.h
        src/engine/SimulatedEngine.cpp
        src/engine/SimulatedEngine.h
        src/models/AudioModel.cpp
        src/models/AudioModel.h
        src/models/GroupModel.cpp
        src/models/GroupModel.h
        src/models/InputFilterModel.cpp
        src/models/InputFilterModel.h
        src/models/InputModel.cpp
        src/models/InputModel.h
        src/controllers/OutputController.cpp
        src/controllers/OutputController.h
        src/controllers/OverlayController.cpp
        src/controllers/OverlayController.h
        src/controllers/PerformanceStats.cpp
        src/controllers/PerformanceStats.h
        src/controllers/SwitcherController.cpp
        src/controllers/SwitcherController.h
        src/app/AppController.cpp
        src/app/AppController.h
)

# O registrador de tipos QML inclui os cabeçalhos pelo nome do arquivo,
# então cada pasta precisa estar no include path (PUBLIC: os testes também usam).
target_include_directories(takeui PUBLIC
    src/core
    src/engine
    src/models
    src/controllers
    src/app
)

target_link_libraries(takeui PUBLIC
    Qt6::Quick
    Qt6::QuickControls2
)

take_set_compiler_options(takeui)

# ---------------------------------------------------------------------------
# Aplicativo
# ---------------------------------------------------------------------------
qt_add_executable(take src/main.cpp)

target_link_libraries(take PRIVATE takeui takeuiplugin)
target_compile_definitions(take PRIVATE TAKE_VERSION="${PROJECT_VERSION}")
take_set_compiler_options(take)

set_target_properties(take PROPERTIES
    OUTPUT_NAME Take
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_GUI_IDENTIFIER app.take.studio
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION}
    WIN32_EXECUTABLE TRUE
)

# Traduções: o texto-fonte é pt_BR. Para outra língua, acrescente o .ts aqui
# e rode `cmake --build --preset macos --target update_translations`.
qt_add_translations(take
    TS_FILES i18n/take_en.ts
    SOURCE_TARGETS take takeui
)

include(GNUInstallDirs)
install(TARGETS take
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

# ---------------------------------------------------------------------------
# Testes
# ---------------------------------------------------------------------------
if(TAKE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
