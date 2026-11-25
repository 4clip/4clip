# Cliente da loja de plugins (docs/plugins/LOJA.md, "Contrato com o 4clip"): catálogo, detalhes
# e download conferido do pacote. Sem QML; o controlador da tela usa esta biblioteca.
qt_add_library(fourclip_plugin_store STATIC
    PackageDownload.cpp
    PackageDownload.h
    PluginStoreClient.cpp
    PluginStoreClient.h
    StoreCatalog.cpp
    StoreCatalog.h
    StoreEndpoints.cpp
    StoreEndpoints.h
    StoreErrors.cpp
    StoreErrors.h
    StoreJson.cpp
    StoreJson.h
    StoreLogging.cpp
    StoreLogging.h
    StorePluginDetails.cpp
    StorePluginDetails.h
    StoreReply.cpp
    StoreReply.h
    StoreResult.h
    StoreTypes.h
)
target_include_directories(fourclip_plugin_store PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(fourclip_plugin_store PUBLIC Qt6::Core Qt6::Network)
fourclip_set_compiler_options(fourclip_plugin_store)
