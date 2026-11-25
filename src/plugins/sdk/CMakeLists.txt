# SDK dos plugins em processo separado (lado do plugin): RemotePluginHost e runPlugin.
# Um plugin externo linka só aqui (o contrato fourclip_plugin_api vem junto).
qt_add_library(fourclip_plugin_sdk STATIC
    ChannelInvite.cpp
    ChannelInvite.h
    ControllerHost.cpp
    ControllerHost.h
    PluginEnvironment.cpp
    PluginEnvironment.h
    PluginRunner.cpp
    PluginRunner.h
    RemotePluginHost.cpp
    RemotePluginHost.h
    RunPlugin.cpp
    RunPlugin.h
    SdkLogging.cpp
    SdkLogging.h
)
target_include_directories(fourclip_plugin_sdk PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(fourclip_plugin_sdk
    PUBLIC fourclip_plugin_api fourclip_plugin_bridge_replica Qt6::Core Qt6::Network Qt6::RemoteObjects)
fourclip_set_compiler_options(fourclip_plugin_sdk)
