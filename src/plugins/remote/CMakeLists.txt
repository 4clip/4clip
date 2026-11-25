# Canal entre o 4clip e um plugin em processo separado (Qt Remote Objects sobre socket local).
#   fourclip_plugin_remote          combinado do canal (BridgeProtocol.h) e conversão dos tipos
#   fourclip_plugin_bridge_source   fonte do PluginBridge.rep, usada pelo 4clip (src/plugins/external)
#   fourclip_plugin_bridge_replica  réplica do PluginBridge.rep, usada pelo SDK (src/plugins/sdk)
qt_add_library(fourclip_plugin_remote STATIC
    BridgeCodec.cpp
    BridgeCodec.h
    BridgeProtocol.h
)
target_include_directories(fourclip_plugin_remote PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(fourclip_plugin_remote PUBLIC fourclip_plugin_api Qt6::Core)
fourclip_set_compiler_options(fourclip_plugin_remote)

qt_add_library(fourclip_plugin_bridge_source STATIC)
qt6_add_repc_sources(fourclip_plugin_bridge_source PluginBridge.rep)
target_include_directories(fourclip_plugin_bridge_source PUBLIC ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(fourclip_plugin_bridge_source PUBLIC fourclip_plugin_remote Qt6::RemoteObjects)
fourclip_set_compiler_options(fourclip_plugin_bridge_source)

qt_add_library(fourclip_plugin_bridge_replica STATIC)
qt6_add_repc_replicas(fourclip_plugin_bridge_replica PluginBridge.rep)
target_include_directories(fourclip_plugin_bridge_replica PUBLIC ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(fourclip_plugin_bridge_replica PUBLIC fourclip_plugin_remote Qt6::RemoteObjects)
fourclip_set_compiler_options(fourclip_plugin_bridge_replica)
