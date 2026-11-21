# Plugin de exemplo em processo separado (take-plugin-exemplo, id app.take.exemplo).
# Só usa o SDK (take_plugin_sdk, que traz o QtNetwork do servidor local) e o QtGui para desenhar
# o quadro. Ver plugin.json. O QML do pacote (qml/) não é compilado: vai como arquivo no pacote.
set(take_exemplo_qml
    ${CMAKE_CURRENT_SOURCE_DIR}/qml/ContadorAba.qml
    ${CMAKE_CURRENT_SOURCE_DIR}/qml/ContadorConfig.qml
    ${CMAKE_CURRENT_SOURCE_DIR}/qml/ContadorPainel.qml
)
qt_add_executable(take-plugin-exemplo
    CounterController.cpp
    CounterController.h
    CounterFrame.cpp
    CounterFrame.h
    CounterPage.cpp
    CounterPage.h
    ExemploIds.h
    ExemploPlugin.cpp
    ExemploPlugin.h
    main.cpp
)
target_link_libraries(take-plugin-exemplo PRIVATE take_plugin_sdk Qt6::Gui)
set_target_properties(take-plugin-exemplo PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
take_set_compiler_options(take-plugin-exemplo)
# A pasta qml/ ao lado do executável: os testes rodam o exemplo do build com essa pasta como a
# "pasta do pacote" (ExternalPluginSpec::workingDirectory).
add_custom_command(TARGET take-plugin-exemplo POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/qml $<TARGET_FILE_DIR:take-plugin-exemplo>/qml
    VERBATIM)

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
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/qml ${take_exemplo_stage}/qml
        COMMAND take-plugin-pack ${take_exemplo_stage} ${take_exemplo_package}
        DEPENDS take-plugin-exemplo take-plugin-pack ${take_exemplo_manifest} ${take_exemplo_qml}
        COMMENT "Montando exemplo-externo.takeplugin"
        VERBATIM)
    add_custom_target(exemplo-externo-pacote ALL DEPENDS ${take_exemplo_package})
endif()
