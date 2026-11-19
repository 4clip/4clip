# Canal entre o Take e um plugin em processo separado (Qt Remote Objects sobre socket local).
#   take_plugin_remote          combinado do canal (BridgeProtocol.h) e conversão dos tipos
#   take_plugin_bridge_source   fonte do PluginBridge.rep, usada pelo Take (src/plugins/external)
#   take_plugin_bridge_replica  réplica do PluginBridge.rep, usada pelo SDK (src/plugins/sdk)
qt_add_library(take_plugin_remote STATIC
    BridgeCodec.cpp
    BridgeCodec.h
    BridgeProtocol.h
)
target_include_directories(take_plugin_remote PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(take_plugin_remote PUBLIC take_plugin_api Qt6::Core)
take_set_compiler_options(take_plugin_remote)

qt_add_library(take_plugin_bridge_source STATIC)
qt6_add_repc_sources(take_plugin_bridge_source PluginBridge.rep)
target_include_directories(take_plugin_bridge_source PUBLIC ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(take_plugin_bridge_source PUBLIC take_plugin_remote Qt6::RemoteObjects)
take_set_compiler_options(take_plugin_bridge_source)

qt_add_library(take_plugin_bridge_replica STATIC)
qt6_add_repc_replicas(take_plugin_bridge_replica PluginBridge.rep)
target_include_directories(take_plugin_bridge_replica PUBLIC ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(take_plugin_bridge_replica PUBLIC take_plugin_remote Qt6::RemoteObjects)
take_set_compiler_options(take_plugin_bridge_replica)
