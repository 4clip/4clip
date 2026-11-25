# Domínio do plugin Placar: lógica pura (esportes, partida, relógio, desfazer, serialização,
# texto do relógio, desenho em QImage, mensagem da página e cores dos times). Só QtCore/QtGui;
# nada aqui depende do 4clip, da rede nem de tradução (os textos traduzidos chegam prontos).
find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui)

add_library(placar_domain STATIC
    MapValues.h
    MatchTypes.h MatchTypes.cpp
    Sport.h Sport.cpp
    GameSetup.h GameSetup.cpp
    SportRules.h SportRules.cpp
    MatchClock.h MatchClock.cpp
    MatchPeriods.h MatchPeriods.cpp
    Match.h Match.cpp
    MatchMap.h MatchMap.cpp
    MatchHistory.h MatchHistory.cpp
    ClockText.h ClockText.cpp
    TeamColors.h TeamColors.cpp
    ScoreboardLook.h ScoreboardLook.cpp
    ScoreboardView.h ScoreboardView.cpp
    BarPainter.h BarPainter.cpp
    FullScreenPainter.h FullScreenPainter.cpp
    ScoreboardPainter.h ScoreboardPainter.cpp
    ScoreboardMessage.h ScoreboardMessage.cpp
)
target_include_directories(placar_domain PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(placar_domain PUBLIC Qt6::Core Qt6::Gui)
target_compile_features(placar_domain PUBLIC cxx_std_20)
if(COMMAND fourclip_set_compiler_options)
    fourclip_set_compiler_options(placar_domain)
endif()

if(FOURCLIP_BUILD_TESTS)
    add_subdirectory(tests)
endif()
