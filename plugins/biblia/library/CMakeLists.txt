# Rede e disco do plugin Bíblia: lista de versões e pacote do Meu Hinário (sem conta), versões
# baixadas em disco, carga em memória fora da thread da interface e downloads.
# Transporte HTTP e arquivo JSON vêm de plugins/common (fourclipplugin_common).
find_package(Qt6 6.8 REQUIRED COMPONENTS Core Network Concurrent)

add_library(biblia_library STATIC
    BibleError.h
    BibleLogging.h BibleLogging.cpp
    DownloadedPackage.h
    BibleClient.h BibleClient.cpp
    BibleStore.h BibleStore.cpp
    LoadedVersions.h LoadedVersions.cpp
    VersionDownloads.h VersionDownloads.cpp
)
set_target_properties(biblia_library PROPERTIES AUTOMOC ON)
target_include_directories(biblia_library PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(biblia_library PUBLIC biblia_domain fourclipplugin_common Qt6::Core Qt6::Network Qt6::Concurrent)
target_compile_features(biblia_library PUBLIC cxx_std_20)
if(COMMAND fourclip_set_compiler_options)
    fourclip_set_compiler_options(biblia_library)
endif()

if(FOURCLIP_BUILD_TESTS)
    add_subdirectory(tests)
endif()
