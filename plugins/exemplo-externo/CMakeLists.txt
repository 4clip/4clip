# Plugin de exemplo em processo separado (take-plugin-exemplo, id app.take.exemplo).
# Só usa o SDK (take_plugin_sdk) e o QtGui para desenhar o quadro. Ver plugin.json.
qt_add_executable(take-plugin-exemplo
    CounterFrame.cpp
    CounterFrame.h
    ExemploIds.h
    ExemploPlugin.cpp
    ExemploPlugin.h
    main.cpp
)
target_link_libraries(take-plugin-exemplo PRIVATE take_plugin_sdk Qt6::Gui)
set_target_properties(take-plugin-exemplo PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
take_set_compiler_options(take-plugin-exemplo)

# Plataforma no formato do plugin.json (PluginPlatform::current no Take).
if(APPLE)
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "arm64|aarch64")
        set(take_exemplo_platform macos-arm64)
    else()
        set(take_exemplo_platform macos-x64)
    endif()
elseif(WIN32)
    set(take_exemplo_platform windows-x64)
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "arm64|aarch64")
    set(take_exemplo_platform linux-arm64)
else()
    set(take_exemplo_platform linux-x64)
endif()

# exemplo-externo.takeplugin sem assinatura (instale com a opção de desenvolvedor). Só existe
# quando a ferramenta de empacotar (tools/pluginpack) faz parte do build. O pacote leva só o
# executável desta plataforma, então o plugin.json dele lista só ela.
if(TARGET take-plugin-pack)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS plugin.json)
    file(READ ${CMAKE_CURRENT_SOURCE_DIR}/plugin.json take_exemplo_json)
    string(JSON take_exemplo_exe GET "${take_exemplo_json}" platforms ${take_exemplo_platform})
    string(JSON take_exemplo_json SET "${take_exemplo_json}" platforms "{}")
    string(JSON take_exemplo_json SET "${take_exemplo_json}" platforms ${take_exemplo_platform} "\"${take_exemplo_exe}\"")
    set(take_exemplo_manifest ${CMAKE_CURRENT_BINARY_DIR}/plugin.json)
    file(WRITE ${take_exemplo_manifest} "${take_exemplo_json}\n")

    set(take_exemplo_stage ${CMAKE_CURRENT_BINARY_DIR}/pacote)
    set(take_exemplo_package ${CMAKE_CURRENT_BINARY_DIR}/exemplo-externo.takeplugin)
    add_custom_command(
        OUTPUT ${take_exemplo_package}
        COMMAND ${CMAKE_COMMAND} -E rm -rf ${take_exemplo_stage}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${take_exemplo_stage}/bin/${take_exemplo_platform}
        COMMAND ${CMAKE_COMMAND} -E copy ${take_exemplo_manifest} ${take_exemplo_stage}/plugin.json
        COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:take-plugin-exemplo> ${take_exemplo_stage}/${take_exemplo_exe}
        COMMAND take-plugin-pack ${take_exemplo_stage} ${take_exemplo_package}
        DEPENDS take-plugin-exemplo take-plugin-pack ${take_exemplo_manifest}
        COMMENT "Montando exemplo-externo.takeplugin"
        VERBATIM)
    add_custom_target(exemplo-externo-pacote ALL DEPENDS ${take_exemplo_package})
endif()
