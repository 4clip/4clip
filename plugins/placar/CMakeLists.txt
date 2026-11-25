# Plugin Placar (vem com o 4clip e começa desligado, como os outros). Ver o desenho em docs/plugins/PLACAR.md
# (etapa sb-modelo).
#   domain/     regras dos esportes, partida, relógio, desfazer, serialização e desenho (testes próprios)
#   app/        o FourclipPlugin (PlacarPlugin), o jogo do preset (MatchHub) e o `controller` do QML
#   qml/        formulário "Adicionar input", aba do painel e janela Placar (módulo FourclipPlacar)
#   resources/  scoreboard.html, a página da fonte de navegador (servida pelo PanelServer comum)
#   tests/      testes do app/ com o FakeHost comum
# Registrado em src/main.cpp depois da Bíblia.
# Só depende do contrato de plugins (fourclip_plugin_api) e de plugins/common, nunca do resto do 4clip.
add_subdirectory(domain)

qt_add_library(placar_plugin STATIC)

qt_add_qml_module(placar_plugin
    URI FourclipPlacar
    VERSION 1.0
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/FourclipPlacar
    DEPENDENCIES FourclipUi
    QML_FILES
        qml/ClockPanel.qml
        qml/ColorSwatches.qml
        qml/LookFields.qml
        qml/MatchActions.qml
        qml/PeriodBar.qml
        qml/ResumeBanner.qml
        qml/ScoreboardForm.qml
        qml/ScoreboardTab.qml
        qml/ScoreboardWindow.qml
        qml/ScoreboardWindowCenter.qml
        qml/ScoreboardWindowHeader.qml
        qml/SportCompactFields.qml
        qml/SportFields.qml
        qml/TeamFields.qml
        qml/TeamRow.qml
        qml/TeamScorePad.qml
    SOURCES
        app/ClockSource.cpp
        app/ClockSource.h
        app/ClockTicker.cpp
        app/ClockTicker.h
        app/ControllerMaps.cpp
        app/ControllerMaps.h
        app/InputBinding.cpp
        app/InputBinding.h
        app/MatchCommands.cpp
        app/MatchCommands.h
        app/MatchEditor.cpp
        app/MatchEditor.h
        app/MatchHub.cpp
        app/MatchHub.h
        app/OnAirWatch.cpp
        app/OnAirWatch.h
        app/PeriodTexts.cpp
        app/PeriodTexts.h
        app/PlacarActions.h
        app/PlacarPlugin.cpp
        app/PlacarPlugin.h
        app/PlacarTexts.cpp
        app/PlacarTexts.h
        app/RecoveryStore.cpp
        app/RecoveryStore.h
        app/ResumeFlow.cpp
        app/ResumeFlow.h
        app/ResumeNotice.cpp
        app/ResumeNotice.h
        app/ScoreboardController.cpp
        app/ScoreboardController.h
        app/ScoreboardDraftPreview.cpp
        app/ScoreboardDraftPreview.h
        app/ScoreboardEvents.cpp
        app/ScoreboardEvents.h
        app/ScoreboardOutput.cpp
        app/ScoreboardOutput.h
        app/ScoreboardState.cpp
        app/ScoreboardState.h
)

# A página do placar, servida em /sb/<token> (recurso :/placar/scoreboard.html, ScoreboardOutput).
qt_add_resources(placar_plugin placar_page
    PREFIX /placar
    BASE resources
    FILES resources/scoreboard.html
)

target_include_directories(placar_plugin PUBLIC app)
target_link_libraries(placar_plugin PUBLIC fourclip_plugin_api placar_domain fourclipplugin_common Qt6::Quick
    Qt6::Network Qt6::WebSockets)
fourclip_set_compiler_options(placar_plugin)

if(FOURCLIP_BUILD_TESTS)
    add_subdirectory(tests)
endif()
