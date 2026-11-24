# Canal entre o Airo e um plugin em processo separado (Qt Remote Objects sobre socket local).
#   airo_plugin_remote          combinado do canal (BridgeProtocol.h) e conversão dos tipos
#   airo_plugin_bridge_source   fonte do PluginBridge.rep, usada pelo Airo (src/plugins/external)
#   airo_plugin_bridge_replica  réplica do PluginBridge.rep, usada pelo SDK (src/plugins/sdk)
qt_add_library(airo_plugin_remote STATIC
    BridgeCodec.cpp
    BridgeCodec.h
    BridgeProtocol.h
)
target_include_directories(airo_plugin_remote PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(airo_plugin_remote PUBLIC airo_plugin_api Qt6::Core)
airo_set_compiler_options(airo_plugin_remote)

qt_add_library(airo_plugin_bridge_source STATIC)
qt6_add_repc_sources(airo_plugin_bridge_source PluginBridge.rep)
target_include_directories(airo_plugin_bridge_source PUBLIC ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(airo_plugin_bridge_source PUBLIC airo_plugin_remote Qt6::RemoteObjects)
airo_set_compiler_options(airo_plugin_bridge_source)

qt_add_library(airo_plugin_bridge_replica STATIC)
qt6_add_repc_replicas(airo_plugin_bridge_replica PluginBridge.rep)
target_include_directories(airo_plugin_bridge_replica PUBLIC ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(airo_plugin_bridge_replica PUBLIC airo_plugin_remote Qt6::RemoteObjects)
airo_set_compiler_options(airo_plugin_bridge_replica)
