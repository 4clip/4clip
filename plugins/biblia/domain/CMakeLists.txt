# Domínio do plugin Bíblia: lógica pura (pacote, passagens, referências, telas, leitura e busca).
# Só QtCore; de plugins/common usa só a normalização da busca (takeplugin_render). Nada aqui
# depende do Take nem da rede.
find_package(Qt6 6.8 REQUIRED COMPONENTS Core)

add_library(biblia_domain STATIC
    BibleTypes.h
    BiblePackage.h BiblePackage.cpp
    PackageReader.h PackageReader.cpp
    Passage.h Passage.cpp
    PassageRules.h PassageRules.cpp
    BookNames.h BookNames.cpp
    ReferenceParser.h ReferenceParser.cpp
    ReferenceFormat.h ReferenceFormat.cpp
    DisplayStyle.h DisplayStyle.cpp
    BibleSlides.h BibleSlides.cpp
    ScreenText.h ScreenText.cpp
    ReadingQueue.h ReadingQueue.cpp
    BibleReading.h BibleReading.cpp
    VerseSearch.h VerseSearch.cpp
)
target_include_directories(biblia_domain PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(biblia_domain PUBLIC takeplugin_render Qt6::Core)
target_compile_features(biblia_domain PUBLIC cxx_std_20)
if(COMMAND take_set_compiler_options)
    take_set_compiler_options(biblia_domain)
endif()

if(TAKE_BUILD_TESTS)
    add_subdirectory(tests)
endif()
