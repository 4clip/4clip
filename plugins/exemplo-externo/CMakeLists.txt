# Plugin de exemplo em processo separado (fourclip-plugin-exemplo, id io.fourclip.exemplo).
# Só usa o SDK (fourclip_plugin_sdk, que traz o QtNetwork do servidor local) e o QtGui para desenhar
# o quadro. Ver plugin.json. O QML do pacote (qml/) não é compilado: vai como arquivo no pacote.
set(fourclip_exemplo_qml
    ${CMAKE_CURRENT_SOURCE_DIR}/qml/ContadorAba.qml
    ${CMAKE_CURRENT_SOURCE_DIR}/qml/ContadorConfig.qml
    ${CMAKE_CURRENT_SOURCE_DIR}/qml/ContadorPainel.qml
)
qt_add_executable(fourclip-plugin-exemplo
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
target_link_libraries(fourclip-plugin-exemplo PRIVATE fourclip_plugin_sdk Qt6::Gui)
set_target_properties(fourclip-plugin-exemplo PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
fourclip_set_compiler_options(fourclip-plugin-exemplo)
# A pasta qml/ ao lado do executável: os testes rodam o exemplo do build com essa pasta como a
# "pasta do pacote" (ExternalPluginSpec::workingDirectory).
add_custom_command(TARGET fourclip-plugin-exemplo POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/qml $<TARGET_FILE_DIR:fourclip-plugin-exemplo>/qml
    VERBATIM)

# Plataforma no formato do plugin.json (PluginPlatform::current no 4clip).
if(APPLE)
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "arm64|aarch64")
        set(fourclip_exemplo_platform macos-arm64)
    else()
        set(fourclip_exemplo_platform macos-x64)
    endif()
elseif(WIN32)
    set(fourclip_exemplo_platform windows-x64)
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "arm64|aarch64")
    set(fourclip_exemplo_platform linux-arm64)
else()
    set(fourclip_exemplo_platform linux-x64)
endif()

# exemplo-externo.fourclipplugin sem assinatura (instale com a opção de desenvolvedor). Só existe
# quando a ferramenta de empacotar (tools/pluginpack) faz parte do build. O pacote leva só o
# executável desta plataforma, então o plugin.json dele lista só ela.
if(TARGET fourclip-plugin-pack)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS plugin.json)
    file(READ ${CMAKE_CURRENT_SOURCE_DIR}/plugin.json fourclip_exemplo_json)
    string(JSON fourclip_exemplo_exe GET "${fourclip_exemplo_json}" platforms ${fourclip_exemplo_platform})
    string(JSON fourclip_exemplo_json SET "${fourclip_exemplo_json}" platforms "{}")
    string(JSON fourclip_exemplo_json SET "${fourclip_exemplo_json}" platforms ${fourclip_exemplo_platform} "\"${fourclip_exemplo_exe}\"")
    set(fourclip_exemplo_manifest ${CMAKE_CURRENT_BINARY_DIR}/plugin.json)
    file(WRITE ${fourclip_exemplo_manifest} "${fourclip_exemplo_json}\n")

    set(fourclip_exemplo_stage ${CMAKE_CURRENT_BINARY_DIR}/pacote)
    set(fourclip_exemplo_package ${CMAKE_CURRENT_BINARY_DIR}/exemplo-externo.fourclipplugin)
    add_custom_command(
        OUTPUT ${fourclip_exemplo_package}
        COMMAND ${CMAKE_COMMAND} -E rm -rf ${fourclip_exemplo_stage}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${fourclip_exemplo_stage}/bin/${fourclip_exemplo_platform}
        COMMAND ${CMAKE_COMMAND} -E copy ${fourclip_exemplo_manifest} ${fourclip_exemplo_stage}/plugin.json
        COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:fourclip-plugin-exemplo> ${fourclip_exemplo_stage}/${fourclip_exemplo_exe}
        COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/qml ${fourclip_exemplo_stage}/qml
        COMMAND fourclip-plugin-pack ${fourclip_exemplo_stage} ${fourclip_exemplo_package}
        DEPENDS fourclip-plugin-exemplo fourclip-plugin-pack ${fourclip_exemplo_manifest} ${fourclip_exemplo_qml}
        COMMENT "Montando exemplo-externo.fourclipplugin"
        VERBATIM)
    add_custom_target(exemplo-externo-pacote ALL DEPENDS ${fourclip_exemplo_package})
endif()
