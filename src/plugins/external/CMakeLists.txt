# Plugins em processo separado, lado do Airo: ExternalPlugin (um AiroPlugin para o
# PluginRegistry), o processo, o canal com token, o Qt Remote Objects e a política de reinício.
# Não depende do resto do Airo: só do contrato (airo_plugin_api) e do canal (src/plugins/remote).
qt_add_library(airo_plugin_external STATIC
    BridgeRules.cpp
    BridgeRules.h
    ControllerLink.cpp
    ControllerLink.h
    ExternalLogging.cpp
    ExternalLogging.h
    ExternalPlugin.cpp
    ExternalPlugin.h
    ExternalPluginSpec.h
    ExternalPluginStatus.cpp
    ExternalPluginStatus.h
    HostBridge.cpp
    HostBridge.h
    LocalServerPort.cpp
    LocalServerPort.h
    PackageQml.cpp
    PackageQml.h
    PackageQmlGuard.cpp
    PackageQmlGuard.h
    PluginChannel.cpp
    PluginChannel.h
    PluginLog.cpp
    PluginLog.h
    PluginProcess.cpp
    PluginProcess.h
    PluginSession.cpp
    PluginSession.h
    PluginToken.cpp
    PluginToken.h
    RestartPolicy.cpp
    RestartPolicy.h
)
target_include_directories(airo_plugin_external PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(airo_plugin_external
    PUBLIC airo_plugin_api airo_plugin_bridge_source Qt6::Core Qt6::Network Qt6::Qml Qt6::RemoteObjects)
airo_set_compiler_options(airo_plugin_external)
