# Domínio do plugin Bíblia: lógica pura (pacote, passagens, referências, telas, leitura e busca).
# Só QtCore; de plugins/common usa só a normalização da busca (fourclipplugin_render). Nada aqui
# depende do 4clip nem da rede.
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
target_link_libraries(biblia_domain PUBLIC fourclipplugin_render Qt6::Core)
target_compile_features(biblia_domain PUBLIC cxx_std_20)
if(COMMAND fourclip_set_compiler_options)
    fourclip_set_compiler_options(biblia_domain)
endif()

if(FOURCLIP_BUILD_TESTS)
    add_subdirectory(tests)
endif()
