# Camada de rede e cache do plugin Meu Hinário: API, login por código, biblioteca local em
# disco, busca local e sincronização. Só QtCore/QtNetwork (QtGui apenas pelo QColor dos tipos).
# Transporte HTTP, arquivo JSON e normalização da busca vêm de plugins/common (fourclipplugin_common).
find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Network)

add_library(meuhinario_library STATIC
    ApiJson.h ApiJson.cpp ApiJsonSettings.cpp
    ApiResult.h ApiResult.cpp
    DeviceLogin.h DeviceLogin.cpp
    HymnSearch.h HymnSearch.cpp
    ImageFormat.h ImageFormat.cpp
    JsonValues.h JsonValues.cpp
    LibraryLogging.h LibraryLogging.cpp
    LibraryStore.h LibraryStore.cpp
    LibrarySync.h LibrarySync.cpp
    LibraryTypes.h
    MeuHinarioClient.h MeuHinarioClient.cpp
    TransportAliases.h
    ../domain/MeuHinarioTypes.h
)
set_target_properties(meuhinario_library PROPERTIES AUTOMOC ON)
target_compile_features(meuhinario_library PUBLIC cxx_std_20)
# Do domínio só usamos o cabeçalho de tipos; não linkamos meuhinario_domain.
target_include_directories(meuhinario_library PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/../domain
)
target_link_libraries(meuhinario_library PUBLIC fourclipplugin_common Qt6::Core Qt6::Gui Qt6::Network)
if(COMMAND fourclip_set_compiler_options)
    fourclip_set_compiler_options(meuhinario_library)
endif()

if(FOURCLIP_BUILD_TESTS OR MEUHINARIO_STANDALONE)
    add_subdirectory(tests)
endif()
