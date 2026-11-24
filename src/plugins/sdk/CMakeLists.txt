# SDK dos plugins em processo separado (lado do plugin): RemotePluginHost e runPlugin.
# Um plugin externo linka só aqui (o contrato airo_plugin_api vem junto).
qt_add_library(airo_plugin_sdk STATIC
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
target_include_directories(airo_plugin_sdk PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(airo_plugin_sdk
    PUBLIC airo_plugin_api airo_plugin_bridge_replica Qt6::Core Qt6::Network Qt6::RemoteObjects)
airo_set_compiler_options(airo_plugin_sdk)
